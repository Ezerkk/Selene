// Selene: which network requests must stop when the app is closing.
#include "libgamestream/RequestGate.hpp"
#include "test_main.hpp"

#include <atomic>
#include <string>
#include <thread>
#include <vector>

using selene::net::ErrorText;
using selene::net::RequestGate;
using selene_test::expect;

int main() {
    RequestGate gate;
    std::atomic_bool cancelled{false};

    // App running: only the caller's own flag stops a request.
    expect(!gate.closing(), "the gate starts open");
    expect(!gate.shouldAbort(nullptr, false), "a running app lets requests go");
    expect(!gate.shouldAbort(&cancelled, false), "an unset caller flag stops nothing");
    cancelled = true;
    expect(gate.shouldAbort(&cancelled, false), "the caller flag stops its request");
    cancelled = false;

    // App closing: everything stops, except what the PC still has to receive.
    gate.close();
    expect(gate.closing(), "the gate is closing");
    expect(gate.shouldAbort(nullptr, false), "closing stops plain requests");
    expect(gate.shouldAbort(&cancelled, false), "closing stops requests that have their own flag");
    expect(!gate.shouldAbort(nullptr, true), "a message the PC still needs survives closing");
    cancelled = true;
    expect(gate.shouldAbort(&cancelled, true), "the caller flag always stops its request");

    // Several workers fail at once: the text is always one whole message.
    ErrorText error;
    expect(error.get().empty(), "no error at first");
    const std::string a(200, 'a');
    const std::string b(300, 'b');
    std::atomic_bool torn{false};
    std::vector<std::thread> workers;
    for (int i = 0; i < 4; i++) {
        workers.emplace_back([&, i] {
            for (int n = 0; n < 20000; n++) {
                error.set(i % 2 ? a : b);
                const std::string now = error.get();
                if (now != a && now != b)
                    torn = true;
            }
        });
    }
    for (auto& worker : workers)
        worker.join();
    expect(!torn, "an error text is never half of another one");
    return selene_test::finish();
}
