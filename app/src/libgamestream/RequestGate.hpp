#pragma once

// Selene: plain C++ helpers for the network layer, kept apart for the host tests.

#include <atomic>
#include <mutex>
#include <string>
#include <utility>

namespace selene::net {

// Closing the app waits for the network workers, and they empty their whole
// queue first: with the PC off that froze the last screen for many seconds.
// Once closed, the gate turns the remaining requests away at once.
class RequestGate {
  public:
    void close() { m_closing.store(true); }
    [[nodiscard]] bool closing() const { return m_closing.load(); }

    // cancelled: the caller's own flag, may be null. finishBeforeExit: the PC
    // still has to get this one (quitting the game), so closing lets it end.
    [[nodiscard]] bool shouldAbort(const std::atomic_bool* cancelled, bool finishBeforeExit) const {
        return (cancelled && cancelled->load()) || (closing() && !finishBeforeExit);
    }

  private:
    std::atomic<bool> m_closing{false};
};

// Last error message, written by any of the network workers. An unguarded
// std::string here could corrupt the heap when two requests failed together.
class ErrorText {
  public:
    void set(std::string text) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_text = std::move(text);
    }
    [[nodiscard]] std::string get() const {
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_text;
    }

  private:
    mutable std::mutex m_mutex;
    std::string m_text;
};

} // namespace selene::net
