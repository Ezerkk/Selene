//
//  abnt2_keymap.hpp
//  Selene
//
//  Brazilian ABNT2 on-screen keyboard data: labels per key position and the
//  key order of each layout. The host's Windows keyboard layout (Portuguese,
//  Brazil ABNT2) turns the key positions into characters.
//  Camada AltGr e tecla ISO: ideia do Artemis-Switch (antoinebou12), GPLv3.
//

#pragma once

#include "keyboard_keys.hpp"

#include <array>
#include <string>
#include <vector>

namespace selene::keyboard {

struct KeyLabel {
    std::string base;
    std::string shift;
    std::string altgr; // empty: no AltGr character on this key
};

// Position of "Português (ABNT2)" in KeyboardView's locale list.
inline constexpr int kAbnt2LocaleIndex = 6;

const std::array<KeyLabel, _VK_KEY_MAX>& abnt2Labels();

// Full-size layout: rows 2-5, only the keys between the special keys
// (before Backspace / between Tab and Enter / after Caps / between the Shifts).
const std::vector<std::vector<KeyboardKeys>>& abnt2FullRows();

// Compact letters page: 3 rows (the last one between Shift and Backspace).
const std::vector<std::vector<KeyboardKeys>>& abnt2CompactRows();

// Compact "123" page: 34 keys, same order as the English 123 page.
const std::vector<KeyboardKeys>& abnt2NumpadKeys();

// Layout used when the user never chose one: ABNT2 only for a pt-BR app.
int defaultKeyboardLocale(const std::string& appLocale);

// Saved index if valid; the default if never chosen (negative); English if
// the saved index is past the end.
int resolveKeyboardLocale(int saved, const std::string& appLocale, int localeCount);

} // namespace selene::keyboard
