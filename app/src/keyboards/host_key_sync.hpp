//
//  host_key_sync.hpp
//  Selene
//
//  What the host has pressed from the on-screen keyboard. Both keyboard paths
//  (stream view and mouse-mode overlay) send through one shared instance, so a
//  toggle like AltGr pressed in one is released by the other, and closing the
//  keyboard can release everything still held.
//

#pragma once

#include "keyboard_keys.hpp"

#include <functional>

namespace selene::keyboard {

using KeySender = std::function<void(KeyboardKeys key, bool down)>;

class HostKeySync {
  public:
    // Sends an event for every key whose state differs from what the host has.
    void sync(const bool* keys, const KeySender& send);
    // Sends a key-up for every key the host still has down.
    void releaseAll(const KeySender& send);

  private:
    bool m_down[_VK_KEY_MAX] = {};
};

HostKeySync& hostKeySync();

} // namespace selene::keyboard
