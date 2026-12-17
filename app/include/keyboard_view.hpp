//
//  keyboard_view.hpp
//  Moonlight
//
//  Created by Даниил Виноградов on 14.06.2021.
//

#pragma once

#include <borealis.hpp>
#include <map>

#include "keyboard_keys.hpp"

struct KeyboardLocale {
    std::string name;
    // [key][0] base, [1] Shift, [2] AltGr (Selene; empty = no AltGr character)
    std::string localization[_VK_KEY_MAX][3];
    std::map<KeyboardKeys, KeyboardKeys> keyMapper;
};

struct KeyboardState {
    bool keys[_VK_KEY_MAX];
    KeyboardState() = default;
};

class KeyboardView;

class ButtonView : public brls::Box {
  public:
    explicit ButtonView(KeyboardView* keyboardView);
    ~ButtonView() override;
    brls::Label* charLabel;
    void setKey(KeyboardKeys key);
    void registerCallback();
    bool triggerType = false;
    KeyboardKeys key;
    std::function<void(void)> event = nullptr;

    void draw(NVGcontext* vg, float x, float y, float width, float height,
              brls::Style style, brls::FrameContext* ctx) override;
    void onFocusGained() override;
    void onFocusLost() override;

  private:
    brls::VoidEvent::Subscription shiftSubscription;
    bool dummy = true;
    bool eventPressed = false;
    bool focusJustGained = false;

    void applyTitle();
    const KeyboardLocale& getCurrentLocale();
    KeyboardView* keyboardView;
};

class KeyboardView : public brls::Box {
  public:
    inline static brls::VoidEvent shiftUpdated;
    static const std::vector<KeyboardLocale>& getLocales();
    // Selene: builds the locale list once (also used by the settings tab).
    static void ensureLocales();
    // Selene: chosen layout, always a valid index into getLocales().
    static int currentLocaleIndex();
    // Selene: sends the on-screen key state to the host. Both keyboard paths
    // (stream view, mouse-mode overlay) share what the host has pressed.
    static void syncKeysToHost();
    // Selene: the keyboard is closing: key-up on the host for every key still
    // held (AltGr, Shift, Ctrl toggles) and clear them.
    static void releaseKeysOnHost();

    explicit KeyboardView(bool focusable);
    ~KeyboardView() override;
    KeyboardState getKeyboardState();
    short getKeyCode(KeyboardKeys key);

    View* getParentNavigationDecision(View* from, View* newFocus,
                                      brls::FocusDirection direction) override;
    void draw(NVGcontext* vg, float x, float y, float width, float height,
              brls::Style style, brls::FrameContext* ctx) override;

  private:
    int keyboardLangLock = -1;
    bool needFocus = false;
    void createCompactLayout();
    void createCompactNumpadLayout();
    void createFullSizedLayout();
    void createEnglishLayout();
    void createAbnt2CompactLayout();
    void addCompactBottomRow();
    void createNumpadLayout(const std::vector<KeyboardKeys>& keys, int langLock, bool altGrRelabels);
    void createFullLayout();
    void createAbnt2FullLayout();
    void addFullTopRow();
    void addFullBottomRow(bool altGrRelabels);
    void releaseAltGr();
    static void changeLang(int lang);
    static void createLocales();
    inline static std::vector<KeyboardLocale> locales;

    friend class ButtonView;
};
