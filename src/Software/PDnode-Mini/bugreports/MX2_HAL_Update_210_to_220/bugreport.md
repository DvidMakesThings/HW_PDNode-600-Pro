## STM32CubeMX2: Software package update modifies locked pin assignments

**MCU:** STM32C5A3VGT6  
**Package update:** HAL Drivers and Device Family Pack from 2.1.0 to 2.2.0
**Official ST Support Ticket:** 00274683
**Created ST Forum Bug Report:** https://community.st.com/stm32cubemx2-mcus-151/stm32cubemx2-software-package-update-modifies-locked-pin-assignments-169765


### Issue description

Updating the HAL and DFP packages of an existing STM32CubeMX2 project causes unintended changes to the hardware pin assignments, including previously locked pins.

The following changes were observed:

| Signal | Original assignment | After package update |
|---|---|---|
| XSPI1_CLK | PA3 | PA10 |
| XSPI1_IO1 | PC10, locked | PA5, unlocked |
| XSPI1_IO3 | PC6, locked | PA0, unlocked |
| XSPI1_IO0 | PC3, locked, AF9 | PC3, unlocked, AF11 |
| XSPI1_IO2 | PC2, locked, AF9 | PC2, unlocked, AF11 |
| XSPI1_NCS1 | PC11, locked, AF9 | PC11, unlocked, AF11 |

Additionally, the debug interface was automatically changed from Serial Wire to JTAG, introducing conflicts with existing pin assignments.

### Steps to reproduce

1. Open an existing STM32C5A3 project using HAL and DFP 2.1.0.
2. Configure and lock the XSPI1 pin assignments.
3. Configure the debug interface as Serial Wire.
4. Update both software packages to version 2.2.0 through Project Settings.
5. Inspect the pin assignments and debug configuration.

### Expected behavior

Updating software packages shall preserve existing hardware configurations, particularly locked pin assignments, alternate functions and debug interface settings.

If a package update introduces an actual hardware configuration incompatibility, the user should be explicitly informed before any changes are applied.

### Actual behavior

Existing pin assignments are modified and their lock states are removed without explicit user approval.

### Impact

This behavior is particularly concerning when working with an already manufactured PCB. Updating software dependencies should not silently invalidate the hardware configuration.

Furthermore, overriding locked pin assignments defeats the purpose of the pin locking functionality.

Please investigate whether this is an issue with the package migration mechanism or the STM32CubeMX2 resource allocation logic.