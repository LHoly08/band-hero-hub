# band-hero-hub

ESP32-C6 hub firmware with C++ and Zig implementations.

The mode (GPIO 20) and reset (GPIO 19) buttons each have a 200 ms debounce
window: the first interrupt acts immediately, and further interrupts from that
button are ignored during the window. Debounce state persists across mode changes.
Adjust `BUTTON_DEBOUNCE_MS` in `include/Utils.hpp` and `main/Zig/src/Util.zig`
to change the delay in both implementations. Timing uses unsigned 32-bit FreeRTOS
ticks with wraparound-safe subtraction; interrupt handlers do not sleep.

Build with CMake 3.31 or newer, C++26, and Espressif's GCC 16.1.0
`riscv32-esp-elf` toolchain. The SDK used for this setup is ESP-IDF
`85c826ecb1` (6.2 development), which selects `esp-16.1.0_20260609`.
The Zig implementation uses Zig 0.15.2.

Activate the updated SDK in each terminal. Clear an inherited Python environment
override if that terminal previously used ESP-IDF 6.1:

```sh
unset IDF_PYTHON_ENV_PATH
. /home/lsdias/esp/esp-idf/export.sh
riscv32-esp-elf-g++ --version
```

From the repository root, build the hub firmware in the usual `build/` directory:

```sh
idf.py -DIMPL=cpp build
```

To build the Zig implementation instead, run `idf.py -DIMPL=zig build`. CMake
builds the Zig library automatically before linking the firmware. The selection
is remembered for subsequent `idf.py build` commands. See [the Zig build notes](main/Zig/README.md).

Flash the firmware and open the serial log:

```sh
idf.py flash monitor
```

## Source layout

The C++ implementation uses `include/Config.hpp`, `Hub.hpp`, `Oled.hpp`,
`Queue.hpp`, and `Utils.hpp`, with implementations in `main/`. Header filenames
are case-sensitive. The Zig implementation lives under `main/Zig/` and calls
ESP-IDF through `main/zig_headers.c`.

## C++ namespace convention

Qualify symbols defined in another file, even when they belong to the current
namespace: `bh::` for project symbols, `std::` for the standard library, and
`::` for APIs and types in the global namespace. Keep same-file names
unqualified when lookup permits; avoid `using namespace` directives.

Retain required class and enum scopes, such as `Hub::loop()` and
`State::WorkingUSB`. Macros have no namespace and stay unqualified, including
`ESP_ERROR_CHECK`, `pdMS_TO_TICKS`, and `stdout`.
