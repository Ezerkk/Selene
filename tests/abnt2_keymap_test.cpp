#include "keyboards/abnt2_keymap.hpp"
#include "keyboards/keyboard_keys.hpp"
#include "test_main.hpp"

#include <set>
#include <string>
#include <vector>

using namespace selene::keyboard;
using selene_test::expect;

namespace {
std::string name(KeyboardKeys key) { return "key " + std::to_string((int)key); }

void expectLabel(KeyboardKeys key, const std::string& base, const std::string& shift) {
    const KeyLabel& label = abnt2Labels()[key];
    expect(label.base == base, name(key) + " base is '" + base + "' (got '" + label.base + "')");
    expect(label.shift == shift, name(key) + " shift is '" + shift + "' (got '" + label.shift + "')");
}

void expectAltGr(KeyboardKeys key, const std::string& altgr) {
    const KeyLabel& label = abnt2Labels()[key];
    expect(label.altgr == altgr, name(key) + " AltGr is '" + altgr + "' (got '" + label.altgr + "')");
}

void expectAllLabelled(const std::vector<KeyboardKeys>& keys, const std::string& where) {
    for (KeyboardKeys key : keys) {
        const KeyLabel& label = abnt2Labels()[key];
        expect(!label.base.empty() && !label.shift.empty(), where + ": " + name(key) + " has base and shift labels");
    }
}

const std::vector<KeyboardKeys> kUsNumpad = {
    VK_ESCAPE, VK_F1,         VK_F2,        VK_F3,    VK_F4,    VK_F5,
    VK_F6,     VK_F7,         VK_F8,        VK_F9,    VK_F10,   VK_F11,
    VK_F12,    VK_OEM_3,      VK_KEY_1,     VK_KEY_2, VK_KEY_3, VK_KEY_4,
    VK_KEY_5,  VK_KEY_6,      VK_KEY_7,     VK_KEY_8, VK_KEY_9, VK_KEY_0,
    VK_OEM_5,  VK_OEM_PERIOD, VK_OEM_COMMA, VK_OEM_1, VK_OEM_2, VK_OEM_7,
    VK_OEM_4,  VK_OEM_6,      VK_OEM_MINUS, VK_OEM_PLUS,
};
} // namespace

int main() {
    // Windows virtual-key codes sent to the host.
    expect(keyboardKeyCode(VK_BACK) == 0x08, "Backspace is 0x08");
    expect(keyboardKeyCode(VK_KEY_A) == 0x41, "A is 0x41");
    expect(keyboardKeyCode(VK_RMENU) == 0xA5, "right Alt (AltGr) is 0xA5");
    expect(keyboardKeyCode(VK_OEM_1) == 0xBA, "OEM_1 is 0xBA");
    expect(keyboardKeyCode(VK_OEM_5) == 0xDC, "OEM_5 is 0xDC");
    expect(keyboardKeyCode(VK_CAPITAL) == 0x14, "CapsLock is 0x14");
    expect(keyboardKeyCode(VK_OEM_102) == 0xE2, "ISO key left of Z is 0xE2");
    expect(keyboardKeyCode(VK_ABNT_C1) == 0xC1, "ABNT_C1 (/ ?) is 0xC1");
    std::set<short> codes;
    for (int i = 0; i < _VK_KEY_MAX; i++) {
        short code = keyboardKeyCode((KeyboardKeys)i);
        expect(code != 0, name((KeyboardKeys)i) + " has a code");
        codes.insert(code);
    }
    expect((int)codes.size() == _VK_KEY_MAX, "every key has its own code");

    // ABNT2 base and shift labels at each US key position.
    expectLabel(VK_OEM_3, "'", "\"");
    expectLabel(VK_KEY_2, "2", "@");
    expectLabel(VK_KEY_6, "6", "¨");
    expectLabel(VK_OEM_MINUS, "-", "_");
    expectLabel(VK_OEM_PLUS, "=", "+");
    expectLabel(VK_OEM_4, "´", "`");
    expectLabel(VK_OEM_6, "[", "{");
    expectLabel(VK_OEM_5, "]", "}");
    expectLabel(VK_OEM_1, "ç", "Ç");
    expectLabel(VK_OEM_7, "~", "^");
    expectLabel(VK_OEM_102, "\\", "|");
    expectLabel(VK_OEM_COMMA, ",", "<");
    expectLabel(VK_OEM_PERIOD, ".", ">");
    expectLabel(VK_OEM_2, ";", ":");
    expectLabel(VK_ABNT_C1, "/", "?");
    for (int i = 0; i < 26; i++) {
        KeyboardKeys key = (KeyboardKeys)(VK_KEY_A + i);
        expectLabel(key, std::string(1, (char)('a' + i)), std::string(1, (char)('A' + i)));
    }
    expect(abnt2Labels()[VK_RMENU].base == "AltGr", "right Alt is labelled AltGr");
    expect(abnt2Labels()[VK_SPACE].base == "Espaço", "space is labelled Espaço");
    expect(abnt2Labels()[VK_BACK].base == "Apagar", "backspace is labelled Apagar");
    expect(abnt2Labels()[VK_RETURN].base == "Enter", "return is labelled Enter");

    // AltGr layer.
    expectAltGr(VK_KEY_1, "¹");
    expectAltGr(VK_KEY_2, "²");
    expectAltGr(VK_KEY_3, "³");
    expectAltGr(VK_KEY_4, "£");
    expectAltGr(VK_KEY_5, "¢");
    expectAltGr(VK_KEY_6, "¬");
    expectAltGr(VK_OEM_PLUS, "§");
    expectAltGr(VK_KEY_Q, "/");
    expectAltGr(VK_KEY_W, "?");
    expectAltGr(VK_KEY_E, "°");
    expectAltGr(VK_OEM_6, "ª");
    expectAltGr(VK_OEM_5, "º");
    // ₢ (U+20A2) is missing from the Switch font: the key shows "Cr$" and the
    // host still types ₢ (AltGr+C on ABNT2).
    expectAltGr(VK_KEY_C, "Cr$");
    expectAltGr(VK_ABNT_C1, "°");
    expectAltGr(VK_KEY_A, "");

    // Full-size rows (only the keys between the special keys).
    const std::vector<std::vector<KeyboardKeys>> fullRows = {
        {VK_OEM_3, VK_KEY_1, VK_KEY_2, VK_KEY_3, VK_KEY_4, VK_KEY_5, VK_KEY_6, VK_KEY_7, VK_KEY_8, VK_KEY_9,
         VK_KEY_0, VK_OEM_MINUS, VK_OEM_PLUS},
        {VK_KEY_Q, VK_KEY_W, VK_KEY_E, VK_KEY_R, VK_KEY_T, VK_KEY_Y, VK_KEY_U, VK_KEY_I, VK_KEY_O, VK_KEY_P,
         VK_OEM_4, VK_OEM_6},
        {VK_KEY_A, VK_KEY_S, VK_KEY_D, VK_KEY_F, VK_KEY_G, VK_KEY_H, VK_KEY_J, VK_KEY_K, VK_KEY_L, VK_OEM_1,
         VK_OEM_7, VK_OEM_5},
        {VK_OEM_102, VK_KEY_Z, VK_KEY_X, VK_KEY_C, VK_KEY_V, VK_KEY_B, VK_KEY_N, VK_KEY_M, VK_OEM_COMMA,
         VK_OEM_PERIOD, VK_OEM_2, VK_ABNT_C1},
    };
    expect(abnt2FullRows() == fullRows, "full-size ABNT2 rows match the physical ABNT2 keyboard");

    const std::vector<std::vector<KeyboardKeys>> compactRows = {
        {VK_KEY_Q, VK_KEY_W, VK_KEY_E, VK_KEY_R, VK_KEY_T, VK_KEY_Y, VK_KEY_U, VK_KEY_I, VK_KEY_O, VK_KEY_P,
         VK_OEM_4},
        {VK_KEY_A, VK_KEY_S, VK_KEY_D, VK_KEY_F, VK_KEY_G, VK_KEY_H, VK_KEY_J, VK_KEY_K, VK_KEY_L, VK_OEM_1,
         VK_OEM_7},
        {VK_KEY_Z, VK_KEY_X, VK_KEY_C, VK_KEY_V, VK_KEY_B, VK_KEY_N, VK_KEY_M, VK_OEM_COMMA, VK_OEM_PERIOD},
    };
    expect(abnt2CompactRows() == compactRows, "compact ABNT2 rows: accents and Ç on the letters page");

    std::vector<KeyboardKeys> numpad = kUsNumpad;
    numpad[27] = VK_ABNT_C1;
    numpad[29] = VK_OEM_102;
    expect(abnt2NumpadKeys() == numpad, "ABNT2 123 page swaps Ç and ~ for / ? and \\ |");

    for (const auto& row : abnt2FullRows())
        expectAllLabelled(row, "full");
    for (const auto& row : abnt2CompactRows())
        expectAllLabelled(row, "compact");
    expectAllLabelled(abnt2NumpadKeys(), "123");

    // Default layout and saved-index resolution.
    expect(defaultKeyboardLocale("pt-BR") == kAbnt2LocaleIndex, "pt-BR app defaults to ABNT2");
    expect(defaultKeyboardLocale("pt") == 0, "Portugal Portuguese is not ABNT2");
    expect(defaultKeyboardLocale("en-US") == 0, "English app defaults to English");
    expect(defaultKeyboardLocale("") == 0, "unknown app locale defaults to English");

    expect(resolveKeyboardLocale(-1, "pt-BR", 7) == 6, "never chosen + pt-BR -> ABNT2");
    expect(resolveKeyboardLocale(-1, "en-US", 7) == 0, "never chosen + en-US -> English");
    expect(resolveKeyboardLocale(3, "pt-BR", 7) == 3, "a saved choice wins over the default");
    expect(resolveKeyboardLocale(7, "pt-BR", 7) == 0, "index past the end falls back to English");
    expect(resolveKeyboardLocale(99, "en-US", 7) == 0, "large index falls back to English");
    expect(resolveKeyboardLocale(-5, "pt", 7) == 0, "negative index with pt -> English");

    return selene_test::finish();
}
