//
//  host_key_sync.cpp
//  Selene
//

#include "host_key_sync.hpp"

namespace selene::keyboard {

void HostKeySync::sync(const bool* keys, const KeySender& send) {
    for (int i = 0; i < _VK_KEY_MAX; i++) {
        if (keys[i] != m_down[i]) {
            m_down[i] = keys[i];
            send((KeyboardKeys)i, keys[i]);
        }
    }
}

void HostKeySync::releaseAll(const KeySender& send) {
    for (int i = 0; i < _VK_KEY_MAX; i++) {
        if (m_down[i]) {
            m_down[i] = false;
            send((KeyboardKeys)i, false);
        }
    }
}

HostKeySync& hostKeySync() {
    static HostKeySync instance;
    return instance;
}

} // namespace selene::keyboard
