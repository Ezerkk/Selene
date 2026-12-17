//
//  abnt2_layout.cpp
//  Selene
//
//  Brazilian ABNT2 on-screen keyboards (compact letters page and full size).
//  Key order and labels come from abnt2_keymap; the host's Windows layout
//  (Portuguese, Brazil ABNT2) turns key positions into characters.
//  Camada AltGr e tecla ISO: ideia do Artemis-Switch (antoinebou12), GPLv3.
//

#include "keyboard_view.hpp"
#include "abnt2_keymap.hpp"

using namespace brls;

void KeyboardView::createAbnt2CompactLayout() {
    clearViews();
    releaseAltGr();
    keyboardLangLock = selene::keyboard::kAbnt2LocaleIndex;

    const auto& rows = selene::keyboard::abnt2CompactRows();

    for (int r = 0; r < 2; r++) {
        Box* row = new Box(Axis::ROW);
        addView(row);

        for (KeyboardKeys key : rows[r]) {
            ButtonView* button = new ButtonView(this);
            button->setKey(key);
            button->setMargins(4, 4, 4, 4);
            row->addView(button);
        }
    }

    Box* thirdRow = new Box(Axis::ROW);
    addView(thirdRow);

    ButtonView* lshiftButton = new ButtonView(this);
    lshiftButton->setKey(VK_RSHIFT);
    lshiftButton->triggerType = true;
    lshiftButton->charLabel->setFontSize(21);
    lshiftButton->setMargins(4, 24, 4, 4);
    lshiftButton->setWidth(120);
    lshiftButton->event = [] { KeyboardView::shiftUpdated.fire(); };
    thirdRow->addView(lshiftButton);

    for (KeyboardKeys key : rows[2]) {
        ButtonView* button = new ButtonView(this);
        button->setKey(key);
        button->setMargins(4, 4, 4, 4);
        thirdRow->addView(button);
    }

    ButtonView* deleteButton = new ButtonView(this);
    deleteButton->setKey(VK_BACK);
    deleteButton->charLabel->setFontSize(21);
    deleteButton->setMargins(4, 4, 4, 24);
    deleteButton->setWidth(120);
    thirdRow->addView(deleteButton);

    addCompactBottomRow();
}

void KeyboardView::createAbnt2FullLayout() {
    clearViews();
    releaseAltGr();
    keyboardLangLock = -1;

    // Every row is 1194 px wide, like the US full-size keyboard.
    const float keyWidth = 74.0f;
    const float backWidth = 120.0f;
    const float tabWidth = 100.0f;
    const float enterWidth = 94.0f;
    const float capsWidth = 202.0f;
    const float shiftWidth = 97.0f;

    const auto& rows = selene::keyboard::abnt2FullRows();

    auto addKeys = [this, keyWidth](Box* row, const std::vector<KeyboardKeys>& keys) {
        for (KeyboardKeys key : keys) {
            ButtonView* button = new ButtonView(this);
            button->setKey(key);
            button->setMargins(4, 4, 4, 4);
            button->setWidth(keyWidth);
            row->addView(button);
        }
    };
    auto addSpecial = [this](Box* row, KeyboardKeys key, float width) {
        ButtonView* button = new ButtonView(this);
        button->setKey(key);
        button->charLabel->setFontSize(21);
        button->setMargins(4, 4, 4, 4);
        button->setWidth(width);
        row->addView(button);
        return button;
    };
    auto addShift = [&addSpecial](Box* row, float width) {
        ButtonView* button = addSpecial(row, VK_RSHIFT, width);
        button->triggerType = true;
        button->event = [] { KeyboardView::shiftUpdated.fire(); };
    };

    // ROW 1: Esc, F1-F12, Del
    addFullTopRow();

    // ROW 2: ' 1-0 - = Apagar
    Box* row2 = new Box(Axis::ROW);
    addView(row2);
    addKeys(row2, rows[0]);
    addSpecial(row2, VK_BACK, backWidth);

    // ROW 3: Tab Q-P ´ [ Enter
    Box* row3 = new Box(Axis::ROW);
    addView(row3);
    addSpecial(row3, VK_TAB, tabWidth);
    addKeys(row3, rows[1]);
    addSpecial(row3, VK_RETURN, enterWidth);

    // ROW 4: Caps A-L Ç ~ ]
    Box* row4 = new Box(Axis::ROW);
    addView(row4);
    addSpecial(row4, VK_CAPITAL, capsWidth);
    addKeys(row4, rows[2]);

    // ROW 5: Shift \ Z-M , . ; / Shift
    Box* row5 = new Box(Axis::ROW);
    addView(row5);
    addShift(row5, shiftWidth);
    addKeys(row5, rows[3]);
    addShift(row5, shiftWidth);

    // ROW 6: language, Ctrl, Win, AltGr, space, arrows
    addFullBottomRow(true);
}
