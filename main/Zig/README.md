# Zig hub firmware

The Zig firmware boots in configuration mode. Pair the instruments in player
order, then press GPIO 20 to begin serial forwarding. See the [hub guide](../../README.md#pair-instruments-and-forward-input)
for pairing and packet layout.

The current checkout has a stray `:1` before the first declaration in
`src/ConfigHub.zig`. Zig stops there with a syntax error when building the
pairing module.

Use Zig 0.15.2. For a standalone library build, first activate ESP-IDF and
configure the project from the repository root:

```sh
idf.py -DIMPL=zig reconfigure
```

Then run from `main/Zig/`:

```sh
zig build
```

The parent project must target ESP32-C6 and be configured with `IMPL=zig`, so
its compilation database contains `main/zig_headers.c`. The build
reads `../../build/config/sdkconfig.h` and `../../build/compile_commands.json` to reuse
its component include paths and locate the ESP toolchain's C library headers.
Reconfigure ESP-IDF if you move the project or change toolchains.

Optional overrides:

```sh
zig build -Doptimize=Debug
zig build -Didf-build-dir=/path/to/esp-idf/build
zig build -Dlibc-include-dir=/path/to/toolchain/libc/include
```

The standalone output is `zig-out/lib/libzig_app.a`. With ESP-IDF activated,
build the complete Zig firmware from the repository root:

```sh
idf.py -DIMPL=zig build
```

CMake runs Zig automatically, then links its library and the C wrappers in
`main/zig_headers.c`. The CMake-managed archive is stored under the selected
ESP-IDF build directory, in `esp-idf/main/zig-out/lib/libzig_app.a`.
Zig checks its cache on every firmware build, including changes to imported C headers.

Select the C++ implementation with `idf.py -DIMPL=cpp build` (the default for a
new build directory). The selected implementation is remembered in the CMake cache.

If you use a custom ESP-IDF build directory, pass the same directory to Zig
with `-Didf-build-dir=/path/to/build`.
