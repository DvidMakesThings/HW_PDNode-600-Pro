# PDnode-Mini Bring-Up Test

Standalone STM32C5A3VGT6 bring-up firmware. HAL, CMSIS and device startup sources
come from `../PDnode-Mini/PDnode-Mini_cmake`; that project is consumed read-only.

## Build

Install CMake >= 3.22, Ninja and GNU Arm Embedded GCC (including newlib-nano).
From this directory:

```sh
cmake --preset debug
cmake --build --preset debug --clean-first
```

`--clean-first` removes compiled outputs before rebuilding. To discard the entire
configuration too, use a new build directory, or `cmake --fresh --preset debug`
with CMake >= 3.24. Never reuse a build directory after changing compilers.

The compiler is found on PATH. Alternatively, pass an installation root or its
`bin` directory (quote paths containing spaces):

```sh
cmake --preset debug -DARM_TOOLCHAIN_DIR="/path/to/arm-toolchain"
```

The `ARM_TOOLCHAIN_DIR` environment variable provides the same default. An explicit
`-D` value takes priority. Machine-specific settings belong in the ignored
`CMakeUserPresets.json`, not in tracked project files. Set `PDNM_DIR` to use the
HAL/CMSIS dependency project from another location. Relative `PDNM_DIR` paths are
resolved against this source directory. A custom `CMAKE_TOOLCHAIN_FILE` can also
be supplied; it must define the ARM compiler, objcopy and size tools.

```sh
cmake --preset release
cmake --build --preset release --clean-first
```

The presets use Ninja. Other generators can be selected in a separate directory:

```sh
cmake -S . -B build/custom -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build/custom --clean-first
```

Outputs: `.elf`, `.hex`, `.bin`, `.map` and `compile_commands.json` under
`build/debug` or `build/release`. Multi-configuration generators put firmware
outputs in their configuration subdirectory; build them with `--config Debug`.
Debug uses `-Og -g3`; Release uses CMake's Release optimization flags.

Validated on Windows with GCC 10.3.1 (PATH), GCC 14.2.1 (explicit toolchain root),
Ninja, and a build path containing spaces. Linux/macOS paths are supported by the
configuration, but those operating systems have not been tested here.

## Atmel-ICE SWD programming and saved test report

Use the Atmel-ICE **ARM** connector, with target VTref, GND, SWDIO and SWCLK
connected. The target needs its own power. Connect nRESET if using `--connect
under-reset`. The existing test firmware probes peripherals, pulses peripheral
reset lines, switches I2C mux channels, and sends a one-shot CAN test frame.

Create a local Python >= 3.9 environment and install the debug tools:

```sh
python -m venv .venv
```

Activate it (`.venv\Scripts\Activate.ps1` in PowerShell, or
`source .venv/bin/activate` on Linux/macOS), then:

```sh
python -m pip install -r requirements-debug.txt
python -m pyocd pack install STM32C5A3VGT6
python -m pyocd list
python scripts/bringup.py --flash
```

The script selects the single connected probe; with multiple probes use
`--probe SERIAL`. It programs only the image's flash sectors, verifies every
ELF load byte by reading flash back, resets the MCU, waits for completion and
reads the firmware report via SWD. Automatic debug-unlock/mass erase is disabled.
For STM32C5A3VGT6, after successful verification it clears a stale
`FLASH_ACR.EMPTY` flag if the boot address points to the verified image. This
volatile flag survives system reset after first programming and can otherwise
keep the MCU in the factory bootloader. No option bytes are changed.
The MCU resumes after the report is collected. USB is not required for this
report, so this procedure does **not** validate USB CDC operation.

Useful options:

```sh
python scripts/bringup.py --flash --frequency 100000 --connect under-reset
python scripts/bringup.py --elf build/release/PDnode-Mini_BringUpTest.elf --flash
```

Without `--flash`, the script first verifies that the attached MCU already has
the exact selected ELF image, then resets and runs it. Each invocation writes a
new timestamped directory under `reports/`; `--output PATH` selects a new,
nonexistent directory. Results include `session.txt`, `result.json` (image hash,
probe, timestamps, verification and test status), and `firmware-report.txt` when
RAM can be read. Connection failures are saved as `ERROR`, never as passing tests.
Exit codes: 0 = all pass, 1 = hardware test failure, 2 = connection/programming/
capture error, 3 = tests skipped. A completed report must agree with the firmware
failure counter. Programming, byte verification, reset and SWD report capture
were validated on the attached STM32C5A3VGT6 with Atmel-ICE at 100 kHz.

The Ethernet test reads UID word 0 using a volatile 32-bit access before deriving
the MAC address bytes. This avoids GCC narrowing the supplied LL getter to byte
loads, which caused a precise bus fault at UID address `0x08FFF803` on this board.
The PD-controller test verifies the mux control register after selecting channel
0, and scans visible addresses on that branch if the configured PD address does
not respond (upstream I2C1 devices remain visible too).

The same report is available over the USB-C management CDC port on DTR assertion;
press `r` to rerun manually. Peripheral reachability is not a full functional,
power-delivery, Ethernet traffic or CAN network qualification.

References: [pyOCD target packs](https://pyocd.io/docs/target_support.html),
[supported debug probes](https://github.com/pyocd/pyOCD),
[GNU ld section types](https://sourceware.org/binutils/docs-2.38/ld/Output-Section-Type.html).
