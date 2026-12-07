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
It enables all four populated USB-PD ports through MCP23017 GPB0..3, the CAN
power supply on PD13, and both USB-A power switches on PD0/PD1. These remain
enabled after testing. GPB4..7 are preserved. The analog mux port A is restored.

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
The mux test scans addresses `0x08..0x77` on channels selected by
`CFG_TCA9548A_SCAN_CHANNEL_MASK` (currently `0x0F`, channels 0..3). Each address
is checked with a write-address probe and a one-byte current-address read.
The report logs every address, both HAL statuses by name, and the received
byte when available. `NEW` marks a response absent from the channels-off
baseline; upstream devices remain visible. Reserved addresses are excluded.
The mux is returned to all channels off after scanning.

Before scanning, the test drives the `CFG_PD_ENABLE_MASK` pins high (currently
GPB0..3; latch first, then output direction), waits 500 ms, and checks IODIRB, OLATB and the actual GPIOB levels.
On revision 1.0.0, the PD EN pull-ups to VIN (R88 and equivalents) are DNP and
the 10k pull-downs hold EN low while the MCP pins are inputs. Reset release alone
does not enable these controllers. The PD test repeats the enable check, verifies
each channel in `CFG_PD_TCA_CHANNEL_MASK` independently, and requires three
matching MPQ4242 manufacturer/device ID pairs (`09:58`) per channel. Each
branch is disconnected afterward, with mux readback and an address-isolation
check. A missing controller or mismatched ID fails the aggregate PD test.
The tested board's fitted part was subsequently confirmed as
`MPQ4242GVE-0001-AEC1-P`. If the normal address probe fails, the test retries
complete manufacturer/device ID register reads three times through open-drain
GPIO I2C at approximately 10 kHz, with 100 ms between attempts. A read of the
known-good MCP23017 checks this independent engine. The mux selection is
verified before switching to GPIO; afterward the normal hardware I2C mode is
restored. This slow I2C retry is diagnostic only and cannot override a failure
at normal speed. Clock stretching is bounded by the configured timeout.

The Ethernet test uses only the ETH1 hardware Clause 22 MDIO controller. PASS
requires successful MAC initialization and 16 stable KSZ8081 ID pairs at the
configured PHY address with the HAL clock divider and no internal pull-up.
On failure, slower hardware MDC dividers and the MCU internal pull-up are
compared diagnostically; these cannot override a failing baseline. MDIO stays
in AF10 throughout. The PHY requires an external MDIO pull-up (R23).
With `CFG_ETH_REQUIRE_GATEWAY=1`, PASS additionally requires link and a validated
ARP reply from `CFG_ETH_GATEWAY_IPV4` (192.168.0.1). Sender IP is 0.0.0.0, so no
unallocated local IPv4 address is claimed. Hardware DMA sends and receives raw
frames; speed/duplex follows PHY auto-negotiation. A failed gateway check also
runs a hardware PHY digital loopback diagnostic, then restores BMCR. Set the
gateway requirement to 0 for cable-independent PHY detection only. GPIO MDIO
is never used. PB1 PHY_LINK_LED is driven according to the observed cable link.

For an oscilloscope capture after the tests, write `g_pd_scope_enable=1` through
the debugger. Every 100 ms the idle loop selects/verifies the configured PD mux
channel, issues write-address probes, and attempts a one-byte current-address
read at the PD address. It writes no PD registers. Inspect TP707 (SCL) and TP706
(SDA) with a 7-bit I2C decoder. `g_pd_scope_cycles`, `g_pd_scope_mux_ctrl` and the
two `g_pd_scope_*_status` variables expose progress. Status values are HAL2 enum
values, not zero-based error codes. Write `g_pd_scope_enable=0` to stop and
disconnect the branch. This mode is off after reset and does not change the
saved test report.

The same report is available over the USB-C management CDC port on DTR assertion;
press `r` to rerun manually. Send `e` for `CDC_ECHO_OK`. The optional host-side
test selects the board by USB serial number, saves its report, then verifies a
fresh command/reply:

```powershell
.\.venv\Scripts\python.exe scripts/cdc_verify.py --serial 0053004C3135511734343235 --output reports/cdc-check
```

Peripheral checks are not PD load/stability or CAN network qualification. The
CAN check observes local TX/RX and the expected missing ACK without another node.

## Extended signal coverage and configuration

`inc/CONFIG.h` is the board map: 7-bit I2C addresses, bus pins, mux channels,
reset/enable polarities, ADC channels/scales, timing and acceptance thresholds.
`CAN_LINKDET/PWREN` (PD14) is explicitly disconnected and never configured or read.

| Function | Pins / route | Check |
|---|---|---|
| EEPROM / MCP / TCA | I2C1 PB6/PB7, 0x50 / 0x20 / 0x70 | ID/register access and reset |
| MPQ4242 port 1..4 | TCA ch0..3, 0x61; MCP GPB0..3 EN high | 09:58 ID, 3 reads each |
| PAC1720 | I2C2 PB10/PB3, 0x4D | 57:5D identity, voltage and signed raw current |
| ADC reference / input current | PE8 ADC3_IN4 / PE9 ADC3_IN5 | Raw codes and mV; INA190A1 estimates |
| Management VBUS / CAN current | PE13 ADC3_IN9 / PE15 ADC3_IN11 | ~3.03V / ~reference at zero load |
| PDB_ADC | PE14 ADC3_IN10 | Mux I7/I6/I5/I4 = ports1..4; I12 = VIN, 11:1 dividers |
| Analog mux | MCP GPA7/6/5/4 = S0/1/2/3, GPA3 = /EN | Select/readback, sample and restore |
| CAN supply / termination | PD13 EN high / PE5 high | Supply off/on current offsets; external TERM pull-up retained |
| USB-A AP22653 | PD0/PD1 EN high, PD6/PD7 FAULTn | Off <0.5V; on 4.5..5.5V; no fault |
| PAC ALERTn | PD5 | Level reported |
| PGOOD_COMBINED | PE3, active high | Level read |
| HEARTBEAT | PA8 AF14, TIM2_CH4 | 1kHz PWM, 1.5s rise + 1.5s fall; duty sweep sampled |
| XSPI W25Q128JV | CONFIG XSPI pin table | JEDEC, UID; single/quad read comparison when QE already set |

ADC external channels use 16-sample averaging and long acquisition. The raw
range is logged. Scaling uses `CFG_ADC_VREF_MV=3400`, measured by the user at
TP1305 on 2026-12-06; TP1308=1.248V and TP502=3.002V cross-check the external
channels. ADC1 VREFINT is also read, but its factory code 1661 and the documented
3.3V factory supply imply an inconsistent ~3.75V rail. This is explicitly logged
as unresolved; `CFG_ADC_USE_FACTORY_VREFINT=0` prevents using it for scaling.
ADC3 is recalibrated after deep power-down. The PDBMUX PASS validates selection
and VIN plausibility, not a 5V contract on every PD port. LED PWM/readback does
not replace visual confirmation.

PAC currents are deliberately **uncompensated**. The schematic's 100-ohm input
resistors and the PAC1720's typical 100uA SENSE+ input bias predict approximately
-10mV differential offset, or -0.5A with a 20mOhm shunt. The observed negative
current is not accepted as calibrated load current. USBPOWER PASS covers
switching, voltage and fault inputs. See DS20005386C, pages 5 and 25.

References: [pyOCD target packs](https://pyocd.io/docs/target_support.html),
[supported debug probes](https://github.com/pyocd/pyOCD),
[GNU ld section types](https://sourceware.org/binutils/docs-2.38/ld/Output-Section-Type.html).

The populated board was updated on 2026-12-06: all four MPQ4242s fitted;
R23 fitted as 1k; port 4 inductor L6 fitted as 10uH instead of 4.7uH.
The bring-up test validates communication, not PD load capability or converter
stability with that inductor. The automatic boot tests do not write PD power
configuration or OTP. The explicit one-shot diagnostic below temporarily
overrides EN_VBUS and restores it inside firmware.

To inspect a connected trigger without restarting the board after this firmware
is installed, run:

```powershell
.\.venv\Scripts\python.exe scripts/pd_snapshot.py --probe J42700032662 --port 1 --samples 3 --output reports/port1-status
```

The output directory must be new. The script verifies the running ELF and asks
the idle firmware to read MPQ registers 0x00..0x38 once per sample. It saves raw
bytes, per-register validity, decoded fields and timestamps to `snapshot.json`.
No MPQ configuration is written and the previous mux selection is restored.
STATUS1/2 are read-to-clear; snapshots preserve these flags, but readback affects
the latched history. PDO selection 0 means no PD contract; STATUS3 alone is not
proof of a contract. CABLE_CAP reports the 3A/5A classification, not the cable's
full e-marker identity. VOUT register values are settings, not measured voltage.

For an explicit Port1 converter-only test:

```powershell
.\.venv\Scripts\python.exe scripts/pd_power_test.py --probe J42700032662 --output reports/port1-power
```

This verifies the running ELF, refuses an attached/faulted port or non-default
voltage control, wakes the digital clock with write-only 0x39=1 (required by
datasheet p52 before modifying registers without an attached sink), and sets
volatile register 0x19 bit7 (EN_VBUS) for ten
200ms measurement intervals. The existing default is 5.15V. Each ADC result is
16-sample averaged. Firmware restores register 0x19 and both muxes even if the
host disconnects; an I2C restore failure removes Port1 external EN as a fallback.
The clock is released with 0x39=0 afterwards unless a sink has become attached.
Results and raw status bytes are saved in result.json. This is not a PD contract
test. TP810 is the SW1 switching node, not VOUT. HS_G drives the optional boost
MOSFET, which is not required for 24V-to-5V buck conversion (MPQ4242 datasheet p23).

ETHPHY reports native MDIO ID stability independently of ETHNET. ETHNET tests
gateway ARP; on failure it also attempts PHY digital and MAC internal loopback.
A MAC loopback pass with PHY loopback failure does not identify a particular
trace/component, but limits the remaining investigation to the path outside
the MAC or its PHY/interface configuration.
