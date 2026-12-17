//
//  keyboard_view.cpp
//  Moonlight
//
//  Created by Даниил Виноградов on 14.06.2021.
//

#include "keyboard_view.hpp"
#include "Settings.hpp"
#include "abnt2_keymap.hpp"
#include "host_key_sync.hpp"
#include <Limelight.h>
#include <chrono>
#include <cmath>
#include <libretro-common/retro_timers.h>

using namespace brls;


std::chrono::high_resolution_clock::time_point rumbleLastButtonClicked;
bool rumblingActive = false;

bool keysState[_VK_KEY_MAX];
bool keysStateInited = false;
brls::InputManager* inputManager = nullptr;

void startRumbling() {
    // Selene: the user can turn off the vibration on key taps.
    if (!Settings::instance().keyboard_rumble())
        return;
    rumbleLastButtonClicked = std::chrono::high_resolution_clock::now();
    if (!rumblingActive) {
        rumblingActive = true;
        inputManager->sendRumble(0, 20000, 20000);
    }
}

ButtonView::ButtonView(KeyboardView* keyboardView)
    : keyboardView(keyboardView) {
    setFocusable(true);
    setHideHighlightBackground(true);
    setHighlightCornerRadius(11);
    setHideClickAnimation(true);

    registerClickAction([](View* view) { return true; });

    if (inputManager == nullptr)
        inputManager = Application::getPlatform()->getInputManager();

    setBackgroundColor(nvgRGB(60, 60, 60));
    setWidth(90);
    setHeight(56);

    setAlignItems(AlignItems::CENTER);
    setJustifyContent(JustifyContent::CENTER);

    charLabel = new Label();
    charLabel->setHorizontalAlign(HorizontalAlign::CENTER);
    charLabel->setVerticalAlign(VerticalAlign::CENTER);
    charLabel->setTextColor(nvgRGB(255, 255, 255));
    charLabel->setFontSize(27);
    addView(charLabel);

    setCornerRadius(8);
    setShadowVisibility(true);
    setShadowType(ShadowType::GENERIC);

    shiftSubscription = KeyboardView::shiftUpdated.subscribe([this] {
        if (!dummy) {
            if ((this->getClickAlpha() == 0 && keysState[this->key]) ||
                (this->getClickAlpha() > 0 && !keysState[this->key]))
                this->playClickAnimation(!keysState[this->key], false, true);
        }
        applyTitle();
    });

    registerCallback();
}

ButtonView::~ButtonView() {
    KeyboardView::shiftUpdated.unsubscribe(shiftSubscription);
}

void ButtonView::draw(NVGcontext* vg, float x, float y, float width,
                      float height, brls::Style style,
                      brls::FrameContext* ctx) {
    Box::draw(vg, x, y, width, height, style, ctx);
    if (!focused)
        return;

    static ControllerState oldController;
    ControllerState controller;
    inputManager->updateUnifiedControllerState(&controller);

    auto button = inputManager->mapControllerState(BUTTON_A);
    if (oldController.buttons[button] != controller.buttons[button]) {
        bool pressed = controller.buttons[button];
        if (!triggerType) {
            if (!dummy) {
                keysState[key] = pressed;
                this->playClickAnimation(!pressed, false, true);
            }
        } else if (pressed) {
            keysState[key] = !keysState[key];
            this->playClickAnimation(!keysState[key], false, true);
        }

        if (event != NULL) {
            if (pressed && !focusJustGained) {
                event();
            }
        }
    }

    focusJustGained = false;
    oldController = controller;
}

void ButtonView::onFocusGained() {
    Box::onFocusGained();
    focusJustGained = true;
}

void ButtonView::onFocusLost() {
    Box::onFocusLost();
    if (!triggerType && !dummy) {
        keysState[key] = false;
        if (this->getClickAlpha() > 0)
            this->playClickAnimation(true, false, true);
    }
}

const KeyboardLocale& ButtonView::getCurrentLocale() {
    int selectedLang = keyboardView->keyboardLangLock != -1
                           ? keyboardView->keyboardLangLock
                           : KeyboardView::currentLocaleIndex();
    return KeyboardView::getLocales()[selectedLang];
}

void ButtonView::applyTitle() {
    if (dummy)
        return;

    // We need to map only key title, virtual keys are constant (which could be a bug in Sunshine)
    KeyboardKeys mappedKey = key;
    const KeyboardLocale& selectedLang = getCurrentLocale();
    if (selectedLang.keyMapper.contains(key)) {
        mappedKey = selectedLang.keyMapper.at(key);
    }

    // Selene: while AltGr is on, keys with an AltGr character show it.
    const std::string& altGrLabel = selectedLang.localization[mappedKey][2];
    if (keysState[VK_RMENU] && !altGrLabel.empty()) {
        charLabel->setText(altGrLabel);
        return;
    }

    bool shifted = keysState[VK_RSHIFT];
    charLabel->setText(selectedLang.localization[mappedKey][shifted]);
}

void ButtonView::setKey(KeyboardKeys key) {

    this->dummy = false;
    this->key = key;
    this->applyTitle();

    if (keysState[key])
        this->playClickAnimation(false, false, true);
}

void ButtonView::registerCallback() {
    auto* tapRecognizer =
        new TapGestureRecognizer([this](TapGestureStatus status, Sound* sound) {
            if (!triggerType) {
                this->playClickAnimation(
                    status.state != brls::GestureState::START, false, true);

                switch (status.state) {
                case brls::GestureState::START:
                    startRumbling();

                    if (!dummy)
                        keysState[key] = true;
                    break;
                case brls::GestureState::END:
                case brls::GestureState::FAILED:
                    if (!dummy)
                        keysState[key] = false;

                    if (event != nullptr)
                        event();
                    break;
                default:
                    if (!dummy)
                        keysState[key] = false;
                    break;
                }
            } else {
                switch (status.state) {
                case brls::GestureState::START:
                    startRumbling();
                    if (!keysState[key])
                        this->playClickAnimation(false, false, true);
                    break;
                case brls::GestureState::FAILED:
                    if (!keysState[key])
                        this->playClickAnimation(true, false, true);
                    break;
                case brls::GestureState::END:
                    keysState[key] = !keysState[key];
                    if (event != nullptr)
                        event();

                    if (!keysState[key])
                        this->playClickAnimation(!keysState[key], false, true);
                    break;
                default:
                    break;
                }
            }
        });
    tapRecognizer->setForceRecognision(true);
    addGestureRecognizer(tapRecognizer);
}

KeyboardView::KeyboardView(bool focusable)
    : Box(Axis::COLUMN), needFocus(focusable) {
    ensureLocales();

    if (!keysStateInited) {
        keysStateInited = true;
        for (int i = 0; i < _VK_KEY_MAX; i++)
            keysState[i] = false;
    }

    setBackgroundColor(nvgRGBA(120, 120, 120, 200));
    setAlignItems(AlignItems::CENTER);
    setPaddingTop(24);
    setPaddingBottom(24);

    switch (Settings::instance().get_keyboard_type()) {
    case COMPACT:
        createCompactLayout();
        break;
    case FULLSIZED:
        createFullSizedLayout();
        break;
    }

    addGestureRecognizer(
        new TapGestureRecognizer([](TapGestureStatus status, Sound* sound) {}));
    addGestureRecognizer(new PanGestureRecognizer(
        [](PanGestureStatus status, Sound* sound) {}, PanAxis::ANY));
}

KeyboardView::~KeyboardView() {
    if (rumblingActive)
        inputManager->sendRumble(0, 0, 0);
}

void KeyboardView::draw(NVGcontext* vg, float x, float y, float width,
                        float height, brls::Style style,
                        brls::FrameContext* ctx) {
    Box::draw(vg, x, y, width, height, style, ctx);

    if (rumblingActive) {
        auto timeNow = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
                            timeNow - rumbleLastButtonClicked)
                            .count();
        if (duration >= 100) {
            inputManager->sendRumble(0, 0, 0);
            rumblingActive = false;
        }
    }
}

KeyboardState KeyboardView::getKeyboardState() {
    KeyboardState state{};

    for (int i = 0; i < _VK_KEY_MAX; i++)
        state.keys[i] = keysState[i];

    return state;
}

short KeyboardView::getKeyCode(KeyboardKeys key) {
    return keyboardKeyCode(key);
}

View* KeyboardView::getParentNavigationDecision(View* from, View* newFocus,
                                                FocusDirection direction) {
    if (newFocus && (direction == FocusDirection::UP ||
                     direction == FocusDirection::DOWN)) {
        View* source = Application::getCurrentFocus();
        void* currentparentUserData = source->getParentUserData();

        Box* sourceParent = source->getParent();
        Box* newParent = newFocus->getParent();

        size_t currentFocusIndex = *((size_t*)currentparentUserData);
        size_t targetFocusIndex =
            round((float)currentFocusIndex /
                  (float)(sourceParent->getChildren().size() - 1) *
                  (float)(newParent->getChildren().size() - 1));

        return newParent->getChildren()[targetFocusIndex];
    }
    return Box::getParentNavigationDecision(from, newFocus, direction);
}

const std::vector<KeyboardLocale>& KeyboardView::getLocales() {
    ensureLocales();
    return locales;
}

void KeyboardView::ensureLocales() {
    if (locales.empty())
        createLocales();
}

int KeyboardView::currentLocaleIndex() {
    ensureLocales();
    int index = Settings::instance().get_keyboard_locale();
    if (index < 0 || index >= (int)locales.size())
        return 0;
    return index;
}

static void sendKeyToHost(KeyboardKeys key, bool down) {
    LiSendKeyboardEvent(keyboardKeyCode(key), down ? KEY_ACTION_DOWN : KEY_ACTION_UP, 0);
}

void KeyboardView::syncKeysToHost() {
    selene::keyboard::hostKeySync().sync(keysState, sendKeyToHost);
}

void KeyboardView::releaseKeysOnHost() {
    for (int i = 0; i < _VK_KEY_MAX; i++)
        keysState[i] = false;
    selene::keyboard::hostKeySync().releaseAll(sendKeyToHost);
}

// Selene: the compact pages have no AltGr key to turn it off, so a layout
// always starts with AltGr released (the host gets the key-up on the next
// input pass).
void KeyboardView::releaseAltGr() {
    if (keysState[VK_RMENU]) {
        keysState[VK_RMENU] = false;
        KeyboardView::shiftUpdated.fire();
    }
}

void KeyboardView::changeLang(int lang) {
    Settings::instance().set_keyboard_locale(lang);
    Settings::instance().save();
    KeyboardView::shiftUpdated.fire();
}
