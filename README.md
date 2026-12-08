# CET 2411 | Week 14 - CityTech Macro Deck

A USB keyboard controller for Raspberry Pi Pico 2 W, native Pico SDK and C++17. After project setup, customize macros in `macro_deck.cpp`.

## 1. Get and build the project

### A. Create the Pico project in VS Code

1. In the VS Code sidebar, open **Raspberry Pi Pico** and choose **New C/C++ Project**. Choose a project location and name the project `macro_deck`. Select **Pico 2 W** (`pico2_w`) and SDK **2.3.1**.
2. Check **Generate C++ code** and **Use project name as entry point file name**. Leave **Console over USB** and **Console over UART** unchecked. Enable CMake Tools integration if you want to try the blue build button.
3. Click **Create**, then click **Compile** in the status bar of the generated project window. Build once before replacing the generated source. Keep the generated `.vscode` settings and `pico_sdk_import.cmake`.

### B. Copy the Week 14 files from GitHub

1. Open the Week 14 repository link supplied by the instructor. Use **Code > Download ZIP** and extract it, or use **Code > HTTPS** and clone the copied URL. You can also open each source file and use **Raw** to copy it.
2. From `CityTech_Macro_Deck`, copy these files directly into your generated project folder, beside `CMakeLists.txt`:

   - `macro_deck.cpp` (replace the generated file)
   - `button.h`, `keyboard.h`, and `macro.h`
   - `tusb_config.h` and `usb_descriptors.c`

### C. Update the generated CMakeLists.txt

Keep the generated SDK setup. Make these edits to the existing target declarations:

1. Add the USB descriptor source to `add_executable`:

   ```cmake
   add_executable(macro_deck macro_deck.cpp usb_descriptors.c)
   ```

2. Replace the existing `target_link_libraries` block:

   ```cmake
   target_link_libraries(macro_deck PRIVATE
       pico_stdlib tinyusb_device tinyusb_board pico_unique_id)
   ```

3. Check that the generated file has these settings. Update the existing lines if necessary:

   ```cmake
   set(CMAKE_CXX_STANDARD 17)
   pico_enable_stdio_uart(macro_deck 0)
   pico_enable_stdio_usb(macro_deck 0)
   target_include_directories(macro_deck PRIVATE ${CMAKE_CURRENT_LIST_DIR})
   pico_add_extra_outputs(macro_deck)
   ```

USB stdio must stay disabled because TinyUSB owns the USB device for keyboard HID. Keep the SDK's default stack size.

### D. Build and flash

Click **Compile** again. Hold **BOOTSEL** while connecting the Pico with a USB data cable, then copy `build/macro_deck.uf2` onto the BOOTSEL drive. Repeat after changing macros.

### Alternative: build the supplied project as-is

If you downloaded or cloned the complete project, open or import the supplied `CityTech_Macro_Deck` folder in VS Code and build it with the Pico extension. Its `CMakeLists.txt` already includes the HID changes and can find SDK 2.3.1 installed by the extension.

Alternatively, with the Pico SDK, its submodules and ARM compiler installed:

```sh
cmake -S . -B build -DPICO_SDK_PATH=/path/to/pico-sdk
cmake --build build
```

## 2. Connect four buttons

Each normally open button goes between GPIO and GND (internal pull-ups). White GP16 (physical pin 21), red GP17 (22), yellow GP18 (24), blue GP19 (25). A shared GND can use physical pin 23. Disconnect power while wiring. No external resistors required for the buttons.

## 3. Try the defaults

Set `macOS = true` in the main file for Mac; otherwise leave false. Use a US keyboard layout. Focus the intended application before pressing a button. Test on disposable documents, never in a terminal or sensitive field. Unplug USB to stop playback.

| Button | Macro | Target |
|---|---|---|
| White | Lab report outline | Blank plain-text document |
| Red | New tab, Brightspace URL | Active browser |
| Yellow | Pico C++ template | Blank plain-text editor; disable auto-indent / auto-pairing if using VS Code |
| Blue | CMake: Build | Active VS Code with CMake Tools and a configured disposable project; confirm command is available |

The host controls focus and shortcut behavior; delays may need adjustment. No automatic typing at startup. Release buttons before using; presses during playback are ignored.

## 4. Exercise

Open `macro_deck.cpp`. Inside `int main()`, find `const bool macOS` and `const std::string macros[4]` just under the button and keyboard declarations. Set `macOS` for your computer, then change one of the four strings to automate a useful task. The entries are white, red, yellow, and blue in that order. Keep the commas between strings. Rebuild, flash and try it.

To follow a button press through the program, start with the loop in `main()`. The `BUTTON` class in `button.h` debounces the input. `parseMacro()` in `macro.h` turns the selected string into keystrokes and waits. The `KEYBOARD` class in `keyboard.h` sends each key press and release over USB while the loop continues reading buttons.

## Macro reference

- Ordinary printable ASCII text is typed automatically (US layout). Actual newline and tab characters send Enter and Tab. C++ raw strings `R"(multiline text)"` preserve actual line breaks and quotes.
- Named keys: `{ENTER}`, `{TAB}`, `{ESC}`, `{BACKSPACE}`, `{DELETE}`, `{SPACE}`, `{UP}`, `{DOWN}`, `{LEFT}`, `{RIGHT}`, `{HOME}`, `{END}`, `{PAGEUP}`, `{PAGEDOWN}`, `{F1}` through `{F12}`. Commands are case-insensitive.
- Chords: `{MOD+S}`, `{CTRL+SHIFT+S}`, `{CMD+C}`, `{ALT+TAB}`. MOD means Ctrl on Windows/Linux or Command on Mac. Explicit CTRL, SHIFT, ALT/OPTION, CMD/GUI/WIN are supported.
- `{WAIT:500}` waits 500 ms without blocking. `{{` and `}}` type literal braces; `{LBRACE}` and `{RBRACE}` also work. Single unmatched braces are invalid. A raw string does not disable macro parsing.
- Limits: 1024 bytes/actions, 5000 ms per wait, 30000 ms total explicit waits. Non-ASCII characters and malformed commands are rejected before playback.

## Library interface

`begin(macOS)`, `update()` (call frequently), `ready()`, `busy()`, `macro(string)`, `type(string)` (literal braces), `press("ENTER")` or `press("MOD+S")`, `valid(string)`, `cancel()`, `setTypingDelay(ms)` (0–1000 ms gap after release). Macro/type/press return false if invalid, busy or disconnected. Key releases are automatic. Do not block the main loop. Disconnect/suspend cancels active playback when detected.

