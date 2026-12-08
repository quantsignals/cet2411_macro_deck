#pragma once

#include "pico/stdlib.h"

class BUTTON {
private:
    static constexpr uint32_t debounceMs = 25;

    unsigned int pin;
    bool stableLevel;
    bool rawLevel;
    bool pressed = false;
    uint32_t lastChangeMs;

public:
    explicit BUTTON(unsigned int buttonPin) : pin(buttonPin) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
        sleep_ms(1);

        rawLevel = gpio_get(pin);
        stableLevel = rawLevel;
        lastChangeMs = to_ms_since_boot(get_absolute_time());
    }

    void update() {
        pressed = false;
        bool currentLevel = gpio_get(pin);
        uint32_t nowMs = to_ms_since_boot(get_absolute_time());

        if (currentLevel != rawLevel) {
            rawLevel = currentLevel;
            lastChangeMs = nowMs;
        }

        // Accept a new level only after it has stayed steady.
        if (rawLevel != stableLevel && nowMs - lastChangeMs >= debounceMs) {
            stableLevel = rawLevel;
            pressed = !stableLevel; // A pulled-up input goes low on press.
        }
    }

    bool justPressed() const {
        return pressed;
    }

    bool down() const {
        return !stableLevel;
    }

    bool rawDown() const {
        return !gpio_get(pin);
    }
};
