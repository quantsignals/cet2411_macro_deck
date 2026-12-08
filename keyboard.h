#pragma once

#include <utility>

#include "pico/stdlib.h"
#include "tusb.h"
#if __has_include("bsp/board_api.h")
#include "bsp/board_api.h"
#else
#include "bsp/board.h"
#endif

#include "macro.h"

class KEYBOARD {
private:
    static constexpr uint32_t keyHoldMs = 12;

    std::vector<Action> actions;
    std::size_t nextAction = 0;
    bool playing = false;
    bool releasePending = false;
    bool resetPending = false;
    uint32_t nextActionMs = 0;
    bool macOS = false;
    uint32_t typingDelayMs = 12;

    static uint32_t nowMs() {
        return to_ms_since_boot(get_absolute_time());
    }

public:
    void begin(bool useMacShortcuts = false) {
        macOS = useMacShortcuts;
        board_init();
        tusb_init();
    }

    void setMac(bool useMacShortcuts) {
        macOS = useMacShortcuts;
    }

    void setTypingDelay(uint32_t delayMs) {
        typingDelayMs = delayMs;
        if (typingDelayMs > 1000) {
            typingDelayMs = 1000;
        }
    }

    bool type(const std::string& text) {
        std::string escaped;
        for (char character : text) {
            escaped += character;
            if (character == '{' || character == '}') {
                escaped += character;
            }
        }
        return macro(escaped);
    }

    // Send a named key or chord, such as press("MOD+S").
    bool press(const std::string& key) {
        if (key.empty() || key.size() > 64 ||
            key.find_first_of("{}") != std::string::npos) {
            return false;
        }
        return macro("{" + key + "}");
    }

    bool busy() const {
        return playing || resetPending;
    }

    bool ready() const {
        return tud_mounted() && !tud_suspended();
    }

    bool valid(const std::string& text) const {
        std::vector<Action> parsedActions;
        return parseMacro(text, macOS, parsedActions);
    }

    bool macro(const std::string& text) {
        if (busy() || !ready()) {
            return false;
        }

        // Check the whole macro before sending the first keystroke.
        std::vector<Action> parsedActions;
        if (!parseMacro(text, macOS, parsedActions)) {
            return false;
        }

        actions = std::move(parsedActions);
        nextAction = 0;
        releasePending = false;
        nextActionMs = nowMs();
        playing = !actions.empty();
        return true;
    }

    void cancel() {
        playing = false;
        releasePending = false;
        resetPending = true;
    }

    void update() {
        tud_task();
        if (!ready()) {
            if (playing || releasePending) {
                cancel();
            }
            return;
        }

        if (resetPending) {
            // An empty report releases all keys and modifiers.
            if (tud_hid_ready() && tud_hid_keyboard_report(0, 0, nullptr)) {
                resetPending = false;
            }
            return;
        }

        // Compare elapsed time so the deadline also works across timer wraparound.
        if (!playing || static_cast<int32_t>(nowMs() - nextActionMs) < 0) {
            return;
        }

        if (releasePending) {
            if (tud_hid_ready() && tud_hid_keyboard_report(0, 0, nullptr)) {
                releasePending = false;
                ++nextAction;
                nextActionMs = nowMs() + typingDelayMs;
            }
            return;
        }

        if (nextAction >= actions.size()) {
            playing = false;
            return;
        }

        const Action& action = actions[nextAction];
        if (action.key == 0) {
            // Schedule the wait and return so the main loop keeps running.
            nextActionMs = nowMs() + action.wait;
            ++nextAction;
            return;
        }

        if (tud_hid_ready()) {
            // A USB keyboard report has six one-byte key slots.
            uint8_t keys[6] = {action.key};
            if (tud_hid_keyboard_report(0, action.mod, keys)) {
                releasePending = true;
                nextActionMs = nowMs() + keyHoldMs;
            }
        }
    }
};
