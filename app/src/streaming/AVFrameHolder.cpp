//
//  DiscoverManager.cpp
//  Moonlight
//
// Created by XITRIX on 31.03.2025.
//

#include "AVFrameHolder.hpp"

#include <algorithm>

namespace {

constexpr size_t kBurstHeadroomFrames = 5;

void freeFrameQueue(std::queue<AVFrame*>& frames) {
    for (; !frames.empty(); frames.pop()) {
        AVFrame* frame = frames.front();
        av_frame_free(&frame);
    }
}

void recycleFrame(std::queue<AVFrame*>& freeQueue, AVFrame*& frame) {
    if (!frame) {
        return;
    }

    av_frame_unref(frame);
    freeQueue.push(frame);
    frame = nullptr;
}

} // namespace

AVFrameQueue::AVFrameQueue() {}

AVFrameQueue::~AVFrameQueue() {
    cleanup();
    freeFrameQueue(freeQueue);
}

size_t AVFrameQueue::capacityFor(size_t configuredQueueSize) {
    return std::max<size_t>(configuredQueueSize, 1) + kBurstHeadroomFrames;
}

bool AVFrameQueue::push(AVFrame* item) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!item) {
        return false;
    }

    if (transferOwnership) {
        return pushTransferredLocked(item);
    }

    AVFrame* queuedFrame = acquireFrameLocked();
    if (!queuedFrame) {
        return false;
    }

    if (av_frame_ref(queuedFrame, item) < 0) {
        av_frame_free(&queuedFrame);
        return false;
    }

    queue.push(queuedFrame);
    pacer.onArrival(std::chrono::steady_clock::now());
    pushesSincePop++;
    maxPushBurstStat = std::max(maxPushBurstStat, pushesSincePop);

    if (queue.size() > limit) {
        const size_t keepFrames = targetBufferedFrames + 1;
        while (queue.size() > keepFrames) {
            AVFrame* droppedFrame = queue.front();
            queue.pop();
            recycleFrame(freeQueue, droppedFrame);
            framesDroppedStat++;
            overflowDropStat++;
        }
        pacer.onOverflow();
    }

    return true;
}

bool AVFrameQueue::pushTransferred(AVFrame* item) {
    std::lock_guard<std::mutex> lock(m_mutex);
    return pushTransferredLocked(item);
}

AVFrame* AVFrameQueue::pop(bool* consumed) {
    std::lock_guard<std::mutex> lock(m_mutex);

    pushesSincePop = 0;

    if (consumed) {
        *consumed = false;
    }

    const auto now = std::chrono::steady_clock::now();
    updateFrameCounterLocked(now);

    const auto decision = pacer.onDraw(queue.size(), now);
    if (decision.resync) {
        playoutResyncStat++;
    }

    if (!decision.show) {
        if (bufferFrame) {
            framesRepeatedStat++;
        }
        if (decision.scheduledHold) {
            scheduledHoldStat++;
        } else if (bufferFrame) {
            fakeFrameUsedStat++;
            if (decision.startupHold) {
                rebufferHoldStat++;
            } else {
                emptyQueueStat++;
            }
        }
        return bufferFrame;
    }

    for (size_t i = 0; i < decision.drop; i++) {
        AVFrame* droppedFrame = queue.front();
        queue.pop();
        recycleFrame(freeQueue, droppedFrame);
        framesDroppedStat++;
        pacingSkipStat++;
    }

    recycleFrame(freeQueue, bufferFrame);
    bufferFrame = queue.front();
    queue.pop();

    if (consumed) {
        *consumed = true;
    }
    localClockPacedFrameStat++;
    countPresentedLocked(bufferFrame, now);

    return bufferFrame;
}

AVFrame* AVFrameQueue::acquireWriteFrame() {
    std::lock_guard<std::mutex> lock(m_mutex);
    return acquireFrameLocked();
}

void AVFrameQueue::recycleWriteFrame(AVFrame*& frame) {
    std::lock_guard<std::mutex> lock(m_mutex);
    recycleFrame(freeQueue, frame);
}

void AVFrameQueue::configure(
    size_t queueLimit, int configuredStreamFps, bool transferOwnershipEnabled, size_t capacityLimit)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const size_t configuredDepth = std::max<size_t>(queueLimit, 1);
    limit = capacityFor(configuredDepth);
    if (capacityLimit)
        limit = std::min(limit, capacityLimit);
    targetBufferedFrames = selene::streaming::reserveForQueueSize(configuredDepth);
    targetBufferedFrames  = std::min(targetBufferedFrames, limit - 1);
    transferOwnership = transferOwnershipEnabled;
#ifdef __SWITCH2__
    using Mode = selene::streaming::FramePacer::Mode;
    const auto mode = transferOwnership ? Mode::OnArrival : Mode::Credit;
#else
    const auto mode = selene::streaming::FramePacer::Mode::Steady;
#endif
    pacer.configure(targetBufferedFrames, limit, configuredStreamFps, mode);
}

void AVFrameQueue::setReserve(size_t reserve) {
    std::lock_guard<std::mutex> lock(m_mutex);
    pacer.setReserve(reserve);
    targetBufferedFrames = pacer.reserve();
}

size_t AVFrameQueue::size() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return queue.size();
}

size_t AVFrameQueue::targetDepth() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return targetBufferedFrames;
}

size_t AVFrameQueue::capacity() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return limit;
}

size_t AVFrameQueue::getFakeFrameUsage() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return fakeFrameUsedStat;
}

size_t AVFrameQueue::getFramesDropStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return framesDroppedStat;
}

size_t AVFrameQueue::getFramesRepeatStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return framesRepeatedStat;
}

size_t AVFrameQueue::getEmptyQueueStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return emptyQueueStat;
}

size_t AVFrameQueue::getRebufferHoldStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return rebufferHoldStat;
}

size_t AVFrameQueue::getOverflowDropStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return overflowDropStat;
}

size_t AVFrameQueue::getPacingSkipStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return pacingSkipStat;
}

size_t AVFrameQueue::getScheduledHoldStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return scheduledHoldStat;
}

size_t AVFrameQueue::getMaxPushBurstStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return maxPushBurstStat;
}

size_t AVFrameQueue::getLocalClockPacedFrameStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return localClockPacedFrameStat;
}

size_t AVFrameQueue::getPlayoutResyncStat() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return playoutResyncStat;
}

double AVFrameQueue::getEstimatedSourceFps() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return pacer.estimatedSourceFps();
}

AVFrame* AVFrameQueue::acquireFrameLocked() {
    AVFrame* frame = nullptr;
    if (!freeQueue.empty()) {
        frame = freeQueue.front();
        freeQueue.pop();
        av_frame_unref(frame);
        return frame;
    }

    frame = av_frame_alloc();
    return frame;
}

bool AVFrameQueue::pushTransferredLocked(AVFrame* item) {
    if (!item) {
        return false;
    }

    queue.push(item);
    pacer.onArrival(std::chrono::steady_clock::now());
    pushesSincePop++;
    maxPushBurstStat = std::max(maxPushBurstStat, pushesSincePop);

    if (queue.size() > limit) {
        const size_t keepFrames = targetBufferedFrames + 1;
        while (queue.size() > keepFrames) {
            AVFrame* droppedFrame = queue.front();
            queue.pop();
            recycleFrame(freeQueue, droppedFrame);
            framesDroppedStat++;
            overflowDropStat++;
        }
        pacer.onOverflow();
    }

    return true;
}

void AVFrameQueue::recordArrival(int64_t pts, std::chrono::steady_clock::time_point arrival) {
    std::lock_guard<std::mutex> lock(m_mutex);
    arrivals[nextArrival] = {pts, arrival};
    nextArrival = (nextArrival + 1) % arrivals.size();
}

FrameCounter AVFrameQueue::frameCounter() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return lastFrameCounter;
}

void AVFrameQueue::updateFrameCounterLocked(std::chrono::steady_clock::time_point now) {
    if (counterStart == std::chrono::steady_clock::time_point{}) {
        counterStart = now;
        counterSkippedBase = framesDroppedStat;
        return;
    }
    if (now - counterStart < std::chrono::seconds(1)) {
        return;
    }

    lastFrameCounter.second++;
    lastFrameCounter.presented = counterPresented;
    lastFrameCounter.skipped = framesDroppedStat - counterSkippedBase;
    if (counterLatencySamples > 0) {
        lastFrameCounter.latencyMs =
            std::chrono::duration<double, std::milli>(counterLatency).count() / counterLatencySamples;
    }

    counterStart = now;
    counterPresented = 0;
    counterSkippedBase = framesDroppedStat;
    counterLatency = std::chrono::nanoseconds::zero();
    counterLatencySamples = 0;
}

void AVFrameQueue::countPresentedLocked(const AVFrame* frame, std::chrono::steady_clock::time_point now) {
    counterPresented++;
    for (auto& arrival : arrivals) {
        if (arrival.pts == frame->pts && arrival.time != std::chrono::steady_clock::time_point{}) {
            counterLatency += now - arrival.time;
            counterLatencySamples++;
            arrival = {};
            break;
        }
    }
}

void AVFrameQueue::cleanup() {
    std::lock_guard<std::mutex> lock(m_mutex);
    arrivals = {};
    nextArrival = 0;
    counterStart = {};
    counterPresented = 0;
    counterSkippedBase = 0;
    counterLatency = std::chrono::nanoseconds::zero();
    counterLatencySamples = 0;
    lastFrameCounter = {};
    fakeFrameUsedStat = 0;
    framesDroppedStat = 0;
    framesRepeatedStat = 0;
    emptyQueueStat = 0;
    rebufferHoldStat = 0;
    overflowDropStat = 0;
    pacingSkipStat = 0;
    scheduledHoldStat = 0;
    pushesSincePop = 0;
    maxPushBurstStat = 0;
    localClockPacedFrameStat = 0;
    playoutResyncStat = 0;
    pacer.reset();

    if (bufferFrame) {
        av_frame_free(&bufferFrame);
    }

    freeFrameQueue(queue);
    freeFrameQueue(freeQueue);
    queue = {};
    freeQueue = {};
}
