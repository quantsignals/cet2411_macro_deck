# CET 2411 | Week 14 - CityTech Macro Deck

A USB keyboard controller for Raspberry Pi Pico 2 W, native Pico SDK and C++17. The same USB cable carries keyboard input and serial debug output. After project setup, customize macros in `macro_deck.cpp`.

## 1. Get and build the project

### A. Create the Pico project in VS Code

1. In the VS Code sidebar, open **Raspberry Pi Pico** and choose **New C/C++ Project**. Choose a project location and name the project `macro_deck`. Select **Pico 2 W** (`pico2_w`) and SDK **2.3.1**.
2. Check **Generate C++ code**, **Use project name as entry point file name**, and **Console over USB**. Leave **Console over UART** unchecked.
3. Click **Create**, then click **Compile** in the status bar of the generated project window. Build once before replacing the generated source. Keep the generated `.vscode` settings and `pico_sdk_import.cmake`.

### B. Copy the Week 14 files from GitHub

1. Open the Week 14 repository link supplied by the instructor. Use **Code > Download ZIP** and extract it, or use **Code > HTTPS** and clone the copied URL. You can also open each source file and use **Raw** to copy it.
2. Find the source files alongside this README in the download. Copy the following files into your generated project folder, beside `CMakeLists.txt`:

   - `macro_deck.cpp` (replace the generated file)
   - `button.h`, `keyboard.h`, and `macro.h`
   - `tusb_config.h` and `usb_descriptors.c`

### C. Update the generated CMakeLists.txt

For the build setup, edit only `CMakeLists.txt`. Keep its generated SDK setup and apply the changes below to the existing entries.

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
   pico_enable_stdio_usb(macro_deck 1)
   target_include_directories(macro_deck PRIVATE ${CMAKE_CURRENT_LIST_DIR})
   pico_add_extra_outputs(macro_deck)
   ```

TinyUSB provides both the keyboard (HID) and serial (CDC) interfaces. USB stdio routes `std::cout` to the CDC port. Keep the SDK's default stack size.

### D. Build and flash

Click **Compile** again. Hold **BOOTSEL** while connecting the Pico with a USB data cable, then copy `build/macro_deck.uf2` onto the BOOTSEL drive. Repeat after changing macros.

## 2. Connect four buttons

Each normally open button goes between GPIO and GND (internal pull-ups). White GP16 (physical pin 21), red GP17 (22), yellow GP18 (24), blue GP19 (25). A shared GND can use physical pin 23. Disconnect power while wiring. No external resistors required for the buttons.

## 3. Try the defaults

The supplied `macro_deck.cpp` sets `macOS = true` for Mac. Set it to `false` on Windows, then rebuild and flash. Use a US keyboard layout. Each macro uses `{BROWSER}` to launch or focus Safari on macOS or Microsoft Edge on Windows before opening a new tab. For the yellow button, select a short sample phrase in the active app first. Unplug USB to stop playback.

| Button | What it does | How to try it |
|---|---|---|
| White (GP16) | Opens the SubwayNow page for Jay St–MetroTech. | Press the button to launch or focus the browser and open the arrivals page. |
| Red (GP17) | Searches YouTube for `lofi hip hop radio`, waits two seconds, then sends three Tabs and Enter. | Check what receives focus. Whether a video starts depends on the page layout and load time. |
| Yellow (GP18) | Copies the selected text, opens a new tab, and submits it to Google with an `explain` prefix. | Select text you are comfortable sending to Google. The macro replaces the clipboard contents when the copy succeeds. |
| Blue (GP19) | Opens a Yelp search centered on New York City College of Technology. | Use Yelp's filters for food and current opening hours. |

The browser controls focus and shortcut behavior. Adjust `{WAIT:...}` in the macro if a tab or page needs longer to load. Release all buttons after connecting the Pico. Presses during playback are ignored.

To see which macro starts, open VS Code Serial Monitor, select the Pico's USB serial port, and start monitoring. Press a button. The monitor should show a line such as `Macro started: Red: YouTube lo-fi search`.

## 4. Exercise

Open `macro_deck.cpp`. Inside `int main()`, find `const bool macOS` and `const std::string macros[4]` just under the button and keyboard declarations. Set `macOS` for your computer, then change one of the four strings to automate a useful task. The entries are white, red, yellow, and blue in that order. Keep the commas between strings and update the matching label in `macroNames`. Rebuild, flash and try it.

To follow a button press through the program, start with the loop in `main()`. The `BUTTON` class in `button.h` debounces the input. `parseMacro()` in `macro.h` turns the selected string into keystrokes and waits. The `KEYBOARD` class in `keyboard.h` sends each key press and release over USB while the loop continues reading buttons.

## Macro reference

- Ordinary printable ASCII text is typed automatically (US layout). Actual newline and tab characters send Enter and Tab. C++ raw strings `R"(multiline text)"` preserve actual line breaks and quotes.
- Named keys: `{ENTER}`, `{TAB}`, `{ESC}`, `{BACKSPACE}`, `{DELETE}`, `{SPACE}`, `{UP}`, `{DOWN}`, `{LEFT}`, `{RIGHT}`, `{HOME}`, `{END}`, `{PAGEUP}`, `{PAGEDOWN}`, `{F1}` through `{F12}`. Commands are case-insensitive.
- Chords: `{MOD+S}`, `{CTRL+SHIFT+S}`, `{CMD+C}`, `{ALT+TAB}`. MOD means Ctrl on Windows/Linux or Command on Mac. Explicit CTRL, SHIFT, ALT/OPTION, CMD/GUI/WIN are supported.
- `{BROWSER}` uses Command+Space to find Safari in Spotlight on macOS. On Windows it uses Win+R and opens a blank page in Edge. Follow it with `{MOD+T}` to start a new tab. If startup is slow, insert another wait, such as `{BROWSER}{WAIT:1000}{MOD+T}`. On Linux, omit `{BROWSER}` and focus the browser manually.
- `{WAIT:500}` waits 500 ms without blocking. `{{` and `}}` type literal braces; `{LBRACE}` and `{RBRACE}` also work. Single unmatched braces are invalid. A raw string does not disable macro parsing.
- Limits: 1024 bytes/actions, 5000 ms per wait, 30000 ms total explicit waits. Non-ASCII characters and malformed commands are rejected before playback.

### Write the browser shortcuts directly

Use `{BROWSER}` for a macro that runs on either Windows or macOS. To write a platform-specific macro, use the shortcuts directly.

**Windows (Win+R).** Run can open a fixed URL in the default browser. It opens the page for you, so this version needs no `{MOD+T}`. The built-in `{BROWSER}` command instead passes `microsoft-edge:about:blank` to Run so the next part of the macro can choose what to open.

```cpp
"{WIN+R}{WAIT:500}{CTRL+A}https://www.subwaynow.app/stations/A41{ENTER}"
```

**macOS (Command+Space).** Open Spotlight, type the browser's app name, then wait for the app to open before sending its keyboard shortcuts. To target Chrome, use `Google Chrome` in place of `Safari`.

```cpp
"{CMD+SPACE}{WAIT:400}Safari{WAIT:400}{ENTER}{WAIT:1800}"
"{CMD+T}{WAIT:400}https://www.subwaynow.app/stations/A41{ENTER}"
```

## Library interface

`begin(macOS)`, `update()` (call frequently), `ready()`, `busy()`, `macro(string)`, `type(string)` (literal braces), `press("ENTER")` or `press("MOD+S")`, `valid(string)`, `cancel()`, `setTypingDelay(ms)` (0–1000 ms gap after release). Macro/type/press return false if invalid, busy or disconnected. Key releases are automatic. Do not block the main loop. Disconnect/suspend cancels active playback when detected.

