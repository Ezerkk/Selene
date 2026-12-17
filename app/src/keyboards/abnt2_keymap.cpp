//
//  abnt2_keymap.cpp
//  Selene
//
//  Camada AltGr e tecla ISO: ideia do Artemis-Switch (antoinebou12), GPLv3.
//

#include "abnt2_keymap.hpp"

namespace selene::keyboard {

namespace {
std::array<KeyLabel, _VK_KEY_MAX> buildAbnt2Labels() {
    std::array<KeyLabel, _VK_KEY_MAX> labels{};
    auto same = [&labels](KeyboardKeys key, const char* text) { labels[key] = {text, text, ""}; };
    auto set = [&labels](KeyboardKeys key, const char* base, const char* shift, const char* altgr = "") {
        labels[key] = {base, shift, altgr};
    };

    same(VK_BACK, "Apagar");
    same(VK_ESCAPE, "Esc");
    same(VK_RETURN, "Enter");
    same(VK_SPACE, "Espaço");
    same(VK_RCONTROL, "Ctrl");
    same(VK_RMENU, "AltGr");
    same(VK_RSHIFT, "Shift");
    same(VK_LWIN, "Win");
    same(VK_TAB, "Tab");
    same(VK_DELETE, "Del");
    same(VK_CAPITAL, "Caps");
    same(VK_DOWN, "↓");
    same(VK_LEFT, "←");
    same(VK_RIGHT, "→");
    same(VK_UP, "↑");
    const char* functionKeys[] = {"F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12"};
    for (int i = 0; i < 12; i++)
        same((KeyboardKeys)(VK_F1 + i), functionKeys[i]);

    for (int i = 0; i < 26; i++) {
        char lower[2] = {(char)('a' + i), 0};
        char upper[2] = {(char)('A' + i), 0};
        set((KeyboardKeys)(VK_KEY_A + i), lower, upper);
    }

    // Number row: shifted symbols and the AltGr layer of ABNT2.
    set(VK_KEY_1, "1", "!", "¹");
    set(VK_KEY_2, "2", "@", "²");
    set(VK_KEY_3, "3", "#", "³");
    set(VK_KEY_4, "4", "$", "£");
    set(VK_KEY_5, "5", "%", "¢");
    set(VK_KEY_6, "6", "¨", "¬");
    set(VK_KEY_7, "7", "&");
    set(VK_KEY_8, "8", "*");
    set(VK_KEY_9, "9", "(");
    set(VK_KEY_0, "0", ")");
    set(VK_OEM_3, "'", "\"");
    set(VK_OEM_MINUS, "-", "_");
    set(VK_OEM_PLUS, "=", "+", "§");

    set(VK_KEY_Q, "q", "Q", "/");
    set(VK_KEY_W, "w", "W", "?");
    set(VK_KEY_E, "e", "E", "°");
    // ₢ is missing from the Switch font; the label says Cr$, the host types ₢.
    set(VK_KEY_C, "c", "C", "Cr$");

    set(VK_OEM_4, "´", "`");
    set(VK_OEM_6, "[", "{", "ª");
    set(VK_OEM_1, "ç", "Ç");
    set(VK_OEM_7, "~", "^");
    set(VK_OEM_5, "]", "}", "º");
    set(VK_OEM_102, "\\", "|");
    set(VK_OEM_COMMA, ",", "<");
    set(VK_OEM_PERIOD, ".", ">");
    set(VK_OEM_2, ";", ":");
    set(VK_ABNT_C1, "/", "?", "°");
    return labels;
}
} // namespace

const std::array<KeyLabel, _VK_KEY_MAX>& abnt2Labels() {
    static const std::array<KeyLabel, _VK_KEY_MAX> labels = buildAbnt2Labels();
    return labels;
}

const std::vector<std::vector<KeyboardKeys>>& abnt2FullRows() {
    static const std::vector<std::vector<KeyboardKeys>> rows = {
        {VK_OEM_3, VK_KEY_1, VK_KEY_2, VK_KEY_3, VK_KEY_4, VK_KEY_5, VK_KEY_6, VK_KEY_7, VK_KEY_8, VK_KEY_9,
         VK_KEY_0, VK_OEM_MINUS, VK_OEM_PLUS},
        {VK_KEY_Q, VK_KEY_W, VK_KEY_E, VK_KEY_R, VK_KEY_T, VK_KEY_Y, VK_KEY_U, VK_KEY_I, VK_KEY_O, VK_KEY_P,
         VK_OEM_4, VK_OEM_6},
        {VK_KEY_A, VK_KEY_S, VK_KEY_D, VK_KEY_F, VK_KEY_G, VK_KEY_H, VK_KEY_J, VK_KEY_K, VK_KEY_L, VK_OEM_1,
         VK_OEM_7, VK_OEM_5},
        {VK_OEM_102, VK_KEY_Z, VK_KEY_X, VK_KEY_C, VK_KEY_V, VK_KEY_B, VK_KEY_N, VK_KEY_M, VK_OEM_COMMA,
         VK_OEM_PERIOD, VK_OEM_2, VK_ABNT_C1},
    };
    return rows;
}

const std::vector<std::vector<KeyboardKeys>>& abnt2CompactRows() {
    static const std::vector<std::vector<KeyboardKeys>> rows = {
        {VK_KEY_Q, VK_KEY_W, VK_KEY_E, VK_KEY_R, VK_KEY_T, VK_KEY_Y, VK_KEY_U, VK_KEY_I, VK_KEY_O, VK_KEY_P,
         VK_OEM_4},
        {VK_KEY_A, VK_KEY_S, VK_KEY_D, VK_KEY_F, VK_KEY_G, VK_KEY_H, VK_KEY_J, VK_KEY_K, VK_KEY_L, VK_OEM_1,
         VK_OEM_7},
        {VK_KEY_Z, VK_KEY_X, VK_KEY_C, VK_KEY_V, VK_KEY_B, VK_KEY_N, VK_KEY_M, VK_OEM_COMMA, VK_OEM_PERIOD},
    };
    return rows;
}

const std::vector<KeyboardKeys>& abnt2NumpadKeys() {
    // The English 123 page with Ç (OEM_1) and ~ ^ (OEM_7), already on the
    // ABNT2 letters page, replaced by / ? (ABNT_C1) and \ | (OEM_102).
    static const std::vector<KeyboardKeys> keys = {
        VK_ESCAPE, VK_F1,         VK_F2,        VK_F3,      VK_F4,    VK_F5,
        VK_F6,     VK_F7,         VK_F8,        VK_F9,      VK_F10,   VK_F11,
        VK_F12,    VK_OEM_3,      VK_KEY_1,     VK_KEY_2,   VK_KEY_3, VK_KEY_4,
        VK_KEY_5,  VK_KEY_6,      VK_KEY_7,     VK_KEY_8,   VK_KEY_9, VK_KEY_0,
        VK_OEM_5,  VK_OEM_PERIOD, VK_OEM_COMMA, VK_ABNT_C1, VK_OEM_2, VK_OEM_102,
        VK_OEM_4,  VK_OEM_6,      VK_OEM_MINUS, VK_OEM_PLUS,
    };
    return keys;
}

int defaultKeyboardLocale(const std::string& appLocale) {
    return appLocale == "pt-BR" ? kAbnt2LocaleIndex : 0;
}

int resolveKeyboardLocale(int saved, const std::string& appLocale, int localeCount) {
    if (saved < 0)
        return defaultKeyboardLocale(appLocale) < localeCount ? defaultKeyboardLocale(appLocale) : 0;
    return saved < localeCount ? saved : 0;
}

} // namespace selene::keyboard
