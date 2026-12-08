// CET 2411 - Week 14: CityTech Macro Deck
#include <iostream>
#include <string>
#include "pico/stdlib.h"
#include "button.h"
#include "keyboard.h"

int main() {
    const int buttonCount = 4;
    BUTTON buttons[buttonCount] = {
        BUTTON(16), // White
        BUTTON(17), // Red
        BUTTON(18), // Yellow
        BUTTON(19)  // Blue
    };
    KEYBOARD keyboard;
    const bool macOS = true; // true on macOS

    // CUSTOMIZE YOUR MACROS HERE (one string per button).
    const std::string macros[4] = {
        // WHITE: Live Subway Arrivals at Jay St-MetroTech (A/C/F/R)
        "{BROWSER}{MOD+T}{WAIT:400}https://www.subwaynow.app/stations/A41{ENTER}",

        // RED: Open YouTube & Auto-Play Lo-Fi Study Beats
        "{BROWSER}{MOD+T}{WAIT:400}https://www.youtube.com/results?search_query=lofi+hip+hop+radio{ENTER}{WAIT:2000}{TAB}{TAB}{TAB}{ENTER}",

        // YELLOW: Explain Highlighted Text (copies selection & searches "explain <text>")
        "{MOD+C}{WAIT:200}{BROWSER}{MOD+T}{WAIT:400}google.com/ai?q=explain {MOD+V}{ENTER}",

        // BLUE: Yelp Food Open Now near City Tech 
        "{BROWSER}{MOD+T}{WAIT:400}https://www.yelp.com/search?find_desc=&find_loc=New+York+City+College+of+Technology{ENTER}"
    };

    // The labels follow the same button order as the macros.
    const char* const macroNames[buttonCount] = {
        "White: Jay St-MetroTech subway arrivals",
        "Red: YouTube lo-fi search",
        "Yellow: Explain selected text",
        "Blue: Yelp near City Tech"
    };

    keyboard.begin(macOS);
    // TinyUSB must be initialized before connecting cout to USB serial.
    stdio_init_all();
    bool armed = false;

    // Service USB, read the button inputs, and start a macro on a new press.
    while (true) {
        keyboard.update();
        bool allReleased = true;
        for (int i = 0; i < buttonCount; ++i) {
            buttons[i].update();
            if (buttons[i].down() || buttons[i].rawDown()) {
                allReleased = false;
            }
        }

        // Wait for all buttons to be released after startup or USB disconnect.
        bool usbReady = keyboard.ready();
        if (!usbReady) {
            armed = false;
        } else if (allReleased) {
            armed = true;
        }

        if (armed && usbReady && !keyboard.busy()) {
            for (int i = 0; i < buttonCount; ++i) {
                if (buttons[i].justPressed()) {
                    if (keyboard.macro(macros[i])) {
                        std::cout << "Macro started: " << macroNames[i] << std::endl;
                    } else {
                        std::cout << "Macro could not start: " << macroNames[i] << std::endl;
                    }
                    break;
                }
            }
        }

        sleep_ms(1);
    }
}
