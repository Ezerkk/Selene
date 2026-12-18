#include "streaming/FramePacer.hpp"
#include "test_main.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

using selene::streaming::FramePacer;
using selene_test::expect;
using selene_test::near;

namespace {

FramePacer::TimePoint at(double ms) {
    return FramePacer::TimePoint{} + std::chrono::hours(1) +
           std::chrono::nanoseconds(static_cast<int64_t>(ms * 1e6));
}

constexpr double kRefreshMs = 1000.0 / 60.0;

// Own generator: the same numbers with every compiler.
struct Random {
    uint64_t state;
    double uniform() {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return static_cast<double>(state >> 11) / 9007199254740992.0;
    }
    double gauss(double sigma) {
        return sigma * std::sqrt(-2.0 * std::log(1.0 - uniform())) * std::cos(6.283185307179586 * uniform());
    }
};

struct Network {
    double sourceFps;
    double jitterMs;
    double spikeChance; // a frame 15-60 ms late
    int streamFps = 60; // what the app asked the host for
    double stallMs = 0; // every 5 s nothing arrives for this long, then all at once
};

// Per minute, except waitMs (average time from arrival to draw).
struct Result {
    double skips = 0;
    double repeats = 0;
    double freezes = 0; // the same frame for two or more extra refreshes
    double waitMs = 0;
    double waitAfterStallMs = 0; // same, for the second that follows each stall
};

// Plays a stream on a 60 Hz screen, with the queue rules of AVFrameQueue.
Result simulate(size_t reserve, const Network& net, FramePacer::Mode mode = FramePacer::Mode::Steady) {
    constexpr double minutes = 10;
    constexpr double endMs = minutes * 60000;
    Random random{0x9E3779B97F4A7C15ull};
    std::vector<double> arrivals;
    for (double t = 0; t < endMs; t += 1000.0 / net.sourceFps) {
        double late = std::fabs(random.gauss(net.jitterMs));
        if (random.uniform() < net.spikeChance)
            late += 15 + 45 * random.uniform();
        const double stallEnd = std::floor(t / 5000) * 5000 + net.stallMs;
        if (t >= 5000 && t + late < stallEnd)
            late = stallEnd - t;
        arrivals.push_back(arrivals.empty() ? t + late : std::max(arrivals.back(), t + late));
    }

    const size_t capacity = reserve + 6;
    FramePacer pacer;
    pacer.configure(reserve, capacity, net.streamFps, mode);
    std::deque<double> queue;
    size_t next = 0, shown = 0, skips = 0, repeats = 0, freezes = 0, sameFrame = 0;
    double wait = 0, stallWait = 0;
    size_t stallShown = 0;
    for (double now = 5; now < endMs; now += kRefreshMs) {
        for (; next < arrivals.size() && arrivals[next] <= now; ++next) {
            queue.push_back(arrivals[next]);
            pacer.onArrival(at(arrivals[next]));
            if (queue.size() > capacity) {
                for (; queue.size() > reserve + 1; ++skips)
                    queue.pop_front();
                pacer.onOverflow();
            }
        }
        const auto decision = pacer.onDraw(queue.size(), at(now));
        if (!decision.show) {
            if (shown > 0) {
                ++repeats;
                freezes += ++sameFrame == 2;
            }
            continue;
        }
        for (size_t i = 0; i < decision.drop; ++i, ++skips)
            queue.pop_front();
        wait += now - queue.front();
        const double sinceStall = std::fmod(now, 5000) - net.stallMs;
        if (now >= 5000 && sinceStall >= 0 && sinceStall < 1000) {
            stallWait += now - queue.front();
            ++stallShown;
        }
        queue.pop_front();
        ++shown;
        sameFrame = 0;
    }
    return {skips / minutes, repeats / minutes, freezes / minutes, wait / static_cast<double>(shown),
            stallWait / static_cast<double>(std::max<size_t>(stallShown, 1))};
}

// A pacer that has been playing a clean 60 fps stream for two seconds.
struct Playing {
    FramePacer pacer;
    double now = 0;
    explicit Playing(size_t reserve) {
        pacer.configure(reserve, reserve + 6, 60, FramePacer::Mode::Steady);
        for (int i = 0; i < 120; ++i) {
            pacer.onArrival(at(now));
            draw(reserve + 1);
        }
    }
    FramePacer::Decision draw(size_t queued) {
        now += kRefreshMs;
        return pacer.onDraw(queued, at(now));
    }
};

void startup() {
    FramePacer pacer;
    pacer.configure(2, 8, 60, FramePacer::Mode::Steady);
    const auto waiting = pacer.onDraw(2, at(0));
    expect(!waiting.show && waiting.startupHold, "reserve 2: two frames are not enough to start");
    const auto started = pacer.onDraw(3, at(kRefreshMs));
    expect(started.show && started.drop == 0 && started.resync, "starts once there is one over the reserve");

    FramePacer low;
    low.configure(0, 6, 60, FramePacer::Mode::Steady);
    expect(!low.onDraw(0, at(0)).show, "reserve 0: nothing to show yet");
    expect(low.onDraw(1, at(kRefreshMs)).show, "reserve 0: shows the first frame at once");
}

void recovery() {
    Playing pause(2);
    pause.now += 600; // app suspended
    const auto resumed = pause.draw(7);
    expect(resumed.show && resumed.drop == 4 && resumed.resync, "after a pause it jumps to the newest frames");

    Playing full(2);
    const auto backlog = full.draw(8);
    expect(backlog.show && backlog.drop == 5 && backlog.resync, "a full queue is cut to the reserve");

    Playing overflow(2);
    overflow.pacer.onOverflow();
    expect(overflow.draw(3).resync, "an overflow resyncs on the next draw");

    Playing ended(2);
    ended.pacer.reset();
    expect(ended.draw(2).startupHold, "a new stream fills the reserve again");
    near(ended.pacer.estimatedSourceFps(), 0.0, 0.0, "and measures the source again");
}

void slowStreams() {
    const auto thirty = simulate(2, {30, 4, 0, 30});
    expect(thirty.skips < 1, "30 fps never skips");
    near(thirty.repeats, 1800, 5, "30 fps shows each frame twice");
    near(thirty.waitMs, 96.7, 2, "30 fps keeps the wait it always had");
}

// The rule for a source close to the screen rate, at each reserve.
void steadyStreams() {
    const std::string names[] = {"reserve 0", "reserve 1", "reserve 2"};
    const double cleanWait[] = {15, 31, 48};
    const double lateSkips[] = {20, 12, 5};
    const double slowerSkips[] = {10, 4, 3}; // a small reserve drops bursts instead of waiting longer
    Result late[3];
    for (size_t reserve = 0; reserve < 3; ++reserve) {
        const auto& name = names[reserve];
        const auto clean = simulate(reserve, {59.8, 3, 0});
        expect(clean.skips <= 2, name + ": 59.8 fps needs no skips");
        expect(clean.waitMs <= cleanWait[reserve], name + ": 59.8 fps does not wait longer");

        late[reserve] = simulate(reserve, {59.8, 4, 0.003});
        expect(late[reserve].skips <= lateSkips[reserve], name + ": few skips with late frames");

        expect(simulate(reserve, {60, 4, 0}).skips <= 2, name + ": 60 fps needs no skips");
        // 60.2 fps really has 12 frames a minute too many.
        expect(simulate(reserve, {60.2, 4, 0}).skips <= 15, name + ": 60.2 fps skips only the surplus");

        const auto slower = simulate(reserve, {57, 4, 0.003});
        expect(slower.skips <= slowerSkips[reserve], name + ": 57 fps barely skips");
        expect(slower.repeats >= 175 && slower.repeats <= 190, name + ": 57 fps repeats what is missing");
    }
    expect(late[2].freezes <= 3, "reserve 2: late frames rarely freeze the picture");
    expect(late[2].freezes < late[1].freezes && late[1].freezes < late[0].freezes,
           "each extra frame in reserve absorbs more late frames");
}

void otherModes() {
    expect(simulate(2, {59.8, 3, 0}, FramePacer::Mode::Credit).skips > 20, "credit mode keeps XITRIX's control");

    FramePacer arrival;
    arrival.configure(2, 8, 60, FramePacer::Mode::OnArrival);
    expect(arrival.onDraw(3, at(0)).show, "on arrival: starts after the reserve");
    expect(arrival.onDraw(1, at(8)).show, "on arrival: shows a frame as soon as it is there");
    expect(arrival.onDraw(0, at(16)).underflow, "on arrival: nothing to show");
}

// A Wi-Fi hiccup delivers its frames together; the wait must not stay long.
void stalls() {
    const std::string names[] = {"reserve 0", "reserve 1", "reserve 2"};
    const double afterStall[] = {30, 45, 55};
    const double overall[] = {18, 33, 48};
    for (size_t reserve = 0; reserve < 3; ++reserve) {
        const auto hiccup = simulate(reserve, {59.8, 3, 0, 60, 60});
        expect(hiccup.waitAfterStallMs <= afterStall[reserve], names[reserve] + ": recovers soon after a 60 ms stall");
        expect(hiccup.waitMs <= overall[reserve],
               names[reserve] + ": stalls barely raise the average wait");
    }
    expect(simulate(2, {59.8, 3, 0, 60, 40}).freezes < 1, "reserve 2 hides a 40 ms stall");
}

// A game that does not hold 60 fps crosses the edge of the steady rule again and
// again. Each crossing used to cost a freeze or a skip.
void nearTheEdge() {
    const std::string names[] = {"reserve 0", "reserve 1", "reserve 2"};
    const double freezes[] = {11, 8, 4};
    const double skips[] = {5, 2, 1};
    for (size_t reserve = 0; reserve < 3; ++reserve) {
        const auto edge = simulate(reserve, {54, 3, 0.003});
        expect(edge.freezes <= freezes[reserve], names[reserve] + ": 54 fps freezes only for late frames");
        expect(edge.skips <= skips[reserve], names[reserve] + ": 54 fps barely skips");

        // Well under the edge the old control still runs (the steady rule would wait far less).
        const auto slow = simulate(reserve, {45, 3, 0.003});
        const auto before = simulate(reserve, {45, 3, 0.003}, FramePacer::Mode::Credit);
        near(slow.skips, before.skips, 1, names[reserve] + ": 45 fps skips as before");
        near(slow.waitMs, before.waitMs, 2, names[reserve] + ": 45 fps waits as before");
        expect(slow.freezes <= before.freezes + 0.5, names[reserve] + ": 45 fps freezes no more than before");
    }
}

// Wi-Fi that loses most of the stream: a few frames, then nothing for a while.
// Returns the longest time a frame waited in the queue.
double longestWait(size_t reserve, int burst, double gapMs) {
    std::deque<double> arrivals, queue;
    for (double t = 0; t < 5000; t += 1000.0 / 57)
        arrivals.push_back(t);
    for (double t = 5000 + gapMs; t < 60000; t += gapMs + burst * 17.5)
        for (int i = 0; i < burst; ++i)
            arrivals.push_back(t + i * 17.5);

    FramePacer pacer;
    pacer.configure(reserve, reserve + 6, 60, FramePacer::Mode::Steady);
    double longest = 0;
    for (double now = 5; now < 60000; now += kRefreshMs) {
        for (; !arrivals.empty() && arrivals.front() <= now; arrivals.pop_front()) {
            queue.push_back(arrivals.front());
            pacer.onArrival(at(arrivals.front()));
        }
        const auto decision = pacer.onDraw(queue.size(), at(now));
        if (!decision.show)
            continue;
        queue.erase(queue.begin(), queue.begin() + static_cast<std::ptrdiff_t>(decision.drop));
        longest = std::max(longest, now - queue.front());
        queue.pop_front();
    }
    return longest;
}

// A newer frame must not sit in the reserve while the picture is frozen.
void brokenStream() {
    for (size_t reserve = 0; reserve < 3; ++reserve)
        for (const int burst : {1, 2, 3, 6, 12})
            for (const double gapMs : {400.0, 1500.0}) {
                const double wait = longestWait(reserve, burst, gapMs);
                expect(wait <= 200, "reserve " + std::to_string(reserve) + ", " + std::to_string(burst) +
                                        " frames every " + std::to_string(static_cast<int>(gapMs)) +
                                        " ms: a frame waited " + std::to_string(static_cast<int>(wait)) + " ms");
            }

    const auto ten = simulate(2, {10, 3, 0, 60});
    expect(ten.waitMs <= 120, "10 fps does not wait for the reserve to fill");
    expect(ten.skips < 1, "and loses no frame");
}

void steadyDecisions() {
    Playing late(2);
    expect(late.draw(2).show && late.draw(1).show, "a late frame uses the reserve");

    Playing low(2);
    for (int i = 0; i < 5; ++i)
        expect(low.draw(2).show, "a short dip keeps playing");
    const auto refill = low.draw(2);
    expect(!refill.show && refill.scheduledHold, "a queue that stays low refills with one repeat");
    expect(low.draw(3).show, "and then keeps playing");

    Playing empty(2);
    const auto first = empty.draw(0);
    expect(!first.show && !first.underflow && first.scheduledHold, "one repeat is normal");
    expect(empty.draw(0).underflow, "two in a row is a freeze");
    expect(!empty.draw(0).underflow, "one freeze counts once");
    const auto back = empty.draw(1);
    expect(back.show && !back.resync, "the next frame shows at once");
    expect(!empty.draw(0).underflow, "a new gap starts counting again");

    Playing surplus(2);
    for (int i = 0; i < 59; ++i)
        expect(surplus.draw(4).drop == 0, "a short surplus is kept");
    const auto trimmed = surplus.draw(4);
    expect(trimmed.show && trimmed.drop == 1, "a surplus that stays for a second loses one frame");
    expect(surplus.draw(4).drop == 0, "one at a time");
}

void reserveChanges() {
    Playing lower(2);
    lower.pacer.setReserve(0);
    const auto cut = lower.draw(3);
    expect(cut.show && cut.drop == 2, "a smaller reserve shortens the wait on the next draw");
    expect(lower.draw(1).show, "and keeps playing");

    Playing higher(0);
    higher.pacer.setReserve(2);
    size_t queued = 1, draws = 0;
    for (; queued < 3 && draws < 30; ++draws) {
        higher.pacer.onArrival(at(higher.now));
        const auto decision = higher.draw(queued);
        expect(decision.drop == 0, "a larger reserve never drops a frame");
        expect(!decision.underflow, "and fills without a freeze");
        queued += decision.show ? 0 : 1; // one frame arrives per refresh
    }
    expect(queued == 3, "the larger reserve is full within half a second");

    Playing limited(2);
    limited.pacer.setReserve(50);
    expect(limited.pacer.reserve() == 7, "the reserve fits in the queue");
}

} // namespace

int main() {
    startup();
    recovery();
    slowStreams();
    steadyStreams();
    otherModes();
    stalls();
    nearTheEdge();
    brokenStream();
    steadyDecisions();
    reserveChanges();
    return selene_test::finish();
}
