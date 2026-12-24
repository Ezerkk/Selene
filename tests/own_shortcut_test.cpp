// Selene: when the app was opened by its own HOME screen shortcut.
#include "utils/OwnShortcut.hpp"
#include "test_main.hpp"

using selene::isOwnShortcut;
using selene_test::expect;

int main() {
    constexpr uint64_t kShortcut = 0x05e7159900a71000; // programs made by sphaira and by Selene
    constexpr uint64_t kGame = 0x01007ef00011e000;     // hbmenu opened over a game
    const char* const selene = "sdmc:/switch/Selene/Selene.nro";

    expect(isOwnShortcut(kShortcut, selene, selene), "a shortcut that opens Selene");
    expect(isOwnShortcut(kShortcut, "/switch/selene/Selene.nro", selene), "same file, written another way");
    expect(isOwnShortcut(kShortcut, "\"sdmc:/my apps/Selene.nro\"\n", "sdmc:/my apps/Selene.nro"),
           "paths with spaces are stored between quotes");
    // sphaira opened by its shortcut and Selene opened from its list: closing goes back to sphaira.
    expect(!isOwnShortcut(kShortcut, "sdmc:/switch/sphaira/sphaira.nro", selene), "a shortcut of another app");
    expect(!isOwnShortcut(kGame, selene, selene), "a real game is never a shortcut");
    expect(!isOwnShortcut(kShortcut, "", ""), "unknown paths never match");
    return selene_test::finish();
}
