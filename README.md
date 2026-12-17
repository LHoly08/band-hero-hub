# band-hero-hub

ESP32-C6 hub firmware with C++ and Zig implementations.

## Pair instruments and forward input

The C++ firmware boots in USB forwarding mode with an empty player list.
Press the mode button (GPIO 20) to enter configuration. Zig starts directly
in configuration. Have each instrument send a four-byte ESP-NOW note packet
to the hub in the desired player order. The OLED lists up to four sender
addresses. Press the mode button again to forward input to the game.

In forwarding mode, the hub accepts four-byte packets from listed senders,
ORs the sender’s list index (0–3) into the low two bits, and writes four
binary bytes to the serial console. Instruments must leave the two player bits clear.
Select LF stdout line endings in ESP-IDF for binary forwarding. With CRLF
enabled, a payload byte of `0x0A` expands to two bytes and breaks framing.
Select the hub’s serial port in the game’s General settings. Pair again after
rebooting, or clear the list with GPIO 19 while in configuration mode.

The mode (GPIO 20) and reset (GPIO 19) buttons each have a 200 ms debounce
window: the first interrupt acts immediately, and further interrupts from that
button are ignored during the window. Debounce state persists across mode changes.
Adjust `BUTTON_DEBOUNCE_MS` in `include/Utils.hpp` and `main/Zig/src/Util.zig`
to change the delay in both implementations. Timing uses unsigned 32-bit FreeRTOS
ticks with wraparound-safe subtraction; interrupt handlers do not sleep.

## Build and flash

Build with CMake 3.31 or newer, C++26, and Espressif's GCC 16.1.0
`riscv32-esp-elf` toolchain. The SDK used for this setup is ESP-IDF
`85c826ecb1` (6.2 development), which selects `esp-16.1.0_20260609`.
The Zig implementation uses Zig 0.15.2.

Activate the updated SDK in each terminal. Clear an inherited Python environment
override if that terminal previously used ESP-IDF 6.1:

```sh
unset IDF_PYTHON_ENV_PATH
# Adjust this path to your ESP-IDF checkout.
. "$HOME/esp/esp-idf/export.sh"
riscv32-esp-elf-g++ --version
```

From the repository root, build the hub firmware in the usual `build/` directory:

```sh
idf.py -DIMPL=cpp build
```

C++ contracts use `enforce` by default. To compile out the checks, run
`idf.py -DIMPL=cpp -DBH_CONTRACT_SEMANTIC=ignore build`. The setting is cached.
Use `-DBH_CONTRACT_SEMANTIC=enforce` to restore the default. The other
supported values are `observe` and `quick_enforce`.

To select the Zig implementation, run `idf.py -DIMPL=zig build`. CMake
builds the Zig library automatically before linking the firmware. The selection
is remembered for subsequent `idf.py build` commands. See the
[Zig build notes](main/Zig/README.md) for standalone library builds and toolchain overrides.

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
