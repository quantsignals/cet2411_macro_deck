#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// One macro action is either a keystroke or a wait (key == 0).
// The USB report uses one byte each for the key and modifier mask.
struct Action {
    uint8_t key = 0;
    uint8_t mod = 0;
    uint32_t wait = 0;
};

inline constexpr std::size_t MAX_MACRO = 1024;
inline constexpr std::size_t MAX_ACTIONS = 1024;
inline constexpr uint32_t MAX_WAIT_MS = 5000;
inline constexpr uint32_t MAX_TOTAL_WAIT_MS = 30000;

// Each bit in the modifier byte represents a different held key.
inline constexpr uint8_t CTRL_MODIFIER = 1;
inline constexpr uint8_t SHIFT_MODIFIER = 2;
inline constexpr uint8_t ALT_MODIFIER = 4;
inline constexpr uint8_t GUI_MODIFIER = 8;

// Map printable ASCII, newlines, and tabs to US keyboard HID usage IDs.
inline bool asciiKey(unsigned char character, Action& action) {
    if (character >= 'a' && character <= 'z') {
        action.key = 4 + character - 'a';
        return true;
    }
    if (character >= 'A' && character <= 'Z') {
        action.key = 4 + character - 'A';
        action.mod = SHIFT_MODIFIER;
        return true;
    }
    if (character >= '1' && character <= '9') {
        action.key = 30 + character - '1';
        return true;
    }

    switch (character) {
        case '0':
            action.key = 39;
            return true;
        case '\n':
            action.key = 40; // Enter
            return true;
        case '\t':
            action.key = 43; // Tab
            return true;
        case ' ':
            action.key = 44; // Space
            return true;
    }

    // Both rows use the same physical keys. Shift selects the second row.
    const std::string unshifted = "-=[]\\;'`,./";
    const std::string shifted = "_+{}|:\"~<>?";
    const uint8_t punctuationKeys[] = {45, 46, 47, 48, 49, 51, 52, 53, 54, 55, 56};

    std::size_t position = unshifted.find(character);
    if (position != std::string::npos) {
        action.key = punctuationKeys[position];
        return true;
    }

    position = shifted.find(character);
    if (position != std::string::npos) {
        action.key = punctuationKeys[position];
        action.mod = SHIFT_MODIFIER;
        return true;
    }

    const std::string shiftedDigits = "!@#$%^&*()";
    position = shiftedDigits.find(character);
    if (position != std::string::npos) {
        action.key = 30 + position;
        action.mod = SHIFT_MODIFIER;
        return true;
    }
    return false;
}

inline bool namedKey(const std::string& name, uint8_t& key) {
    if (name.size() == 1 &&
        ((name[0] >= 'A' && name[0] <= 'Z') ||
         (name[0] >= '0' && name[0] <= '9'))) {
        Action action;
        asciiKey(name[0], action);
        key = action.key;
        return true;
    }

    struct NamedKey {
        const char* name;
        uint8_t code;
    };

    const NamedKey keys[] = {
        {"ENTER", 40}, {"ESC", 41}, {"ESCAPE", 41}, {"BACKSPACE", 42},
        {"TAB", 43}, {"SPACE", 44}, {"DELETE", 76}, {"HOME", 74},
        {"END", 77}, {"PAGEUP", 75}, {"PAGEDOWN", 78}, {"RIGHT", 79},
        {"LEFT", 80}, {"DOWN", 81}, {"UP", 82}, {"LBRACE", 47}, {"RBRACE", 48}
    };

    for (const NamedKey& entry : keys) {
        if (name == entry.name) {
            key = entry.code;
            return true;
        }
    }
    for (int number = 1; number <= 12; ++number) {
        if (name == "F" + std::to_string(number)) {
            key = 57 + number;
            return true;
        }
    }
    return false;
}

inline bool parseChord(const std::string& command, bool macOS, Action& action) {
    std::size_t start = 0;
    std::size_t plus = command.find('+');

    // Everything before the last plus sign is a modifier name.
    while (plus != std::string::npos) {
        const std::string modifier = command.substr(start, plus - start);
        if (modifier == "CTRL") {
            action.mod |= CTRL_MODIFIER;
        } else if (modifier == "SHIFT") {
            action.mod |= SHIFT_MODIFIER;
        } else if (modifier == "ALT" || modifier == "OPTION") {
            action.mod |= ALT_MODIFIER;
        } else if (modifier == "CMD" || modifier == "GUI" || modifier == "WIN") {
            action.mod |= GUI_MODIFIER;
        } else if (modifier == "MOD") {
            if (macOS) {
                action.mod |= GUI_MODIFIER;
            } else {
                action.mod |= CTRL_MODIFIER;
            }
        } else {
            return false;
        }

        start = plus + 1;
        plus = command.find('+', start);
    }

    const std::string keyName = command.substr(start);
    if (!namedKey(keyName, action.key)) {
        return false;
    }
    if (keyName == "LBRACE" || keyName == "RBRACE") {
        action.mod |= SHIFT_MODIFIER;
    }
    return true;
}

inline bool parseWait(const std::string& digits, Action& action) {
    if (digits.empty() || digits.size() > 4) {
        return false;
    }
    for (char digit : digits) {
        if (digit < '0' || digit > '9') {
            return false;
        }
        action.wait = action.wait * 10 + (digit - '0');
    }
    return action.wait <= MAX_WAIT_MS;
}

// Read a macro from left to right and store one action at a time.
inline bool parseMacro(const std::string& text, bool macOS, std::vector<Action>& actions) {
    actions.clear();
    if (text.size() > MAX_MACRO) {
        return false;
    }

    uint32_t totalWaitMs = 0;
    std::size_t position = 0;
    while (position < text.size()) {
        Action action;
        char character = text[position];
        bool isBrace = character == '{' || character == '}';
        bool isDoubleBrace = isBrace && position + 1 < text.size() &&
                             text[position + 1] == character;

        if (isDoubleBrace) {
            asciiKey(character, action);
            position += 2;
        } else if (character == '{') {
            std::size_t end = text.find('}', position + 1);
            if (end == std::string::npos) {
                return false;
            }

            std::string command = text.substr(position + 1, end - position - 1);
            position = end + 1;
            for (char& letter : command) {
                letter = std::toupper(static_cast<unsigned char>(letter));
            }

            if (command == "BROWSER") {
                // Open Safari through Spotlight or Edge through the Run dialog.
                // These fixed sequences contain only basic macro commands.
                std::string launchSequence;
                if (macOS) {
                    launchSequence = "{CMD+SPACE}{WAIT:400}Safari{WAIT:400}{ENTER}{WAIT:1800}";
                } else {
                    launchSequence = "{WIN+R}{WAIT:500}{CTRL+A}microsoft-edge:about:blank{ENTER}{WAIT:1800}";
                }

                std::vector<Action> launchActions;
                if (!parseMacro(launchSequence, macOS, launchActions)) {
                    return false;
                }
                if (launchActions.size() > MAX_ACTIONS - actions.size()) {
                    return false;
                }
                for (const Action& launchAction : launchActions) {
                    totalWaitMs += launchAction.wait;
                }
                if (totalWaitMs > MAX_TOTAL_WAIT_MS) {
                    return false;
                }
                for (const Action& launchAction : launchActions) {
                    actions.push_back(launchAction);
                }
                continue;
            }

            if (command.compare(0, 5, "WAIT:") == 0) {
                if (!parseWait(command.substr(5), action)) {
                    return false;
                }
                totalWaitMs += action.wait;
                if (totalWaitMs > MAX_TOTAL_WAIT_MS) {
                    return false;
                }
            } else if (!parseChord(command, macOS, action)) {
                return false;
            }
        } else {
            if (character == '}' || !asciiKey(character, action)) {
                return false;
            }
            ++position;
        }

        if (actions.size() >= MAX_ACTIONS) {
            return false;
        }
        actions.push_back(action);
    }
    return true;
}
