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
    std::string localization[_VK_KEY_MAX][2];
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
    KeyboardLocale getCurrentLocale();
    KeyboardView* keyboardView;
};

class KeyboardView : public brls::Box {
  public:
    inline static brls::VoidEvent shiftUpdated;
    inline static std::vector<KeyboardLocale> getLocales() { return locales; }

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
    void createEnglishLayout();
    void createNumpadLayout();
    void createFullLayout();
    static void changeLang(int lang);
    void createLocales();
    inline static std::vector<KeyboardLocale> locales;

    friend class ButtonView;
};
