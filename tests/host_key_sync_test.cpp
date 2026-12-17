#include "keyboards/host_key_sync.hpp"
#include "test_main.hpp"

#include <utility>
#include <vector>

using selene::keyboard::HostKeySync;
using selene_test::expect;

namespace {
struct Recorder {
    std::vector<std::pair<KeyboardKeys, bool>> events;
    selene::keyboard::KeySender sender() {
        return [this](KeyboardKeys key, bool down) { events.emplace_back(key, down); };
    }
};
} // namespace

int main() {
    bool keys[_VK_KEY_MAX] = {};

    {
        HostKeySync sync;
        Recorder host;
        keys[VK_RMENU] = true;
        sync.sync(keys, host.sender());
        expect(host.events.size() == 1 && host.events[0] == std::make_pair(VK_RMENU, true),
               "turning AltGr on sends one key-down");
        sync.sync(keys, host.sender());
        expect(host.events.size() == 1, "an unchanged state sends nothing");

        keys[VK_RMENU] = false;
        sync.sync(keys, host.sender());
        expect(host.events.size() == 2 && host.events[1] == std::make_pair(VK_RMENU, false),
               "turning AltGr off sends the key-up");
    }

    {
        // Keyboard closed while AltGr and Shift are on: the host must get the
        // key-ups even though no keyboard is left to diff against.
        HostKeySync sync;
        Recorder host;
        keys[VK_RMENU] = true;
        keys[VK_RSHIFT] = true;
        sync.sync(keys, host.sender());
        host.events.clear();

        sync.releaseAll(host.sender());
        expect(host.events.size() == 2, "closing the keyboard releases both held keys");
        bool altGrUp = false, shiftUp = false;
        for (auto& [key, down] : host.events) {
            altGrUp |= key == VK_RMENU && !down;
            shiftUp |= key == VK_RSHIFT && !down;
        }
        expect(altGrUp && shiftUp, "the releases are key-ups for AltGr and Shift");

        host.events.clear();
        sync.releaseAll(host.sender());
        expect(host.events.empty(), "releasing twice sends nothing more");

        keys[VK_RMENU] = false;
        keys[VK_RSHIFT] = false;
        sync.sync(keys, host.sender());
        expect(host.events.empty(), "a cleared keyboard after the release sends nothing");
    }

    {
        // Two keyboard paths (stream view and mouse-mode overlay) share what the
        // host has down: one path presses, the other must be able to release.
        Recorder host;
        bool pressed[_VK_KEY_MAX] = {};
        pressed[VK_RMENU] = true;
        selene::keyboard::hostKeySync().sync(pressed, host.sender());
        bool cleared[_VK_KEY_MAX] = {};
        selene::keyboard::hostKeySync().sync(cleared, host.sender());
        expect(&selene::keyboard::hostKeySync() == &selene::keyboard::hostKeySync(), "one shared host state");
        expect(host.events.size() == 2 && host.events[1] == std::make_pair(VK_RMENU, false),
               "a key pressed through one path is released through the other");
    }

    return selene_test::finish();
}
