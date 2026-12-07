---
pagetitle: Release Notes for USBX SW Pack
lang: en
---

::: {.row}
::: {.col-sm-12 .col-lg-4}

<center>
# Release Notes for
# <mark>USBX SW Pack</mark>
</center>

# Purpose

STM32Cube enables developers to achieve design success. With a comprehensive suite of professional development tools and embedded software components, STM32Cube allows developers to differentiate products, streamline design cycles, and reduce costs. STM32Cube ecosystem supports all design steps, including selection, configuration, development, debugging, programming, and monitoring.
The STM32Cube embedded software offer provides ready-to-use software components that can be added to a project. It includes STM32 peripheral driver APIs with two levels of abstraction, middleware, board drivers, and examples. There are several distribution channels, including the STM32CubeMX2 tool, the ST website, and GitHub. All embedded software comes with enhanced online documentation, with flowcharts and user sequences.

**USBX** is an USB stack middleware for STM32 microcontrollers, supporting both device and host roles. It provides a configurable set of USB classes and basic USB protocol functionality. USBX is RTOS‑agnostic and can be integrated in bare‑metal or RTOS‑based applications.
software comes with enhanced online documentation, with flowcharts and user sequences.

More documentation is available at [**USBX SW Pack online documentation**](https://dev.st.com/stm32cube-docs/mw-usbx/latest/en/index.html)
:::

::: {.col-sm-12 .col-lg-8}
# Update history
::: {.collapse}
<input type="checkbox" id="collapse-section-2.3.0" checked aria-hidden="true">
<label for="collapse-section-2.3.0" aria-hidden="true">__2.3.0 / 26-October-2026__</label>
<div>

## Main changes
- Update of USBX to [**USBX V6.5.2 version**](https://github.com/eclipse-threadx/usbx/releases/tag/v6.5.2.202603_rel).
- Miscellaneous updates to .config files.
- Fixes to provide full audio class support.

## Contents
- USBX full stack support (device and host classes), for both bare‑metal and RTOS, with STM32 PCD/HCD integration and USB device descriptor management.

## Known limitations

- None

## Development toolchains and compilers

- IAR Embedded Workbench for ARM (EWARM) toolchain V9.60.3 + ST-LINK
- MDK-ARM Keil uVision V5.42
- STM32CubeIDE for Visual Studio Code (GCC13 compiler)

## Supported devices and boards

- STM32C5 series.
- STM32G5 series.
- STM32V8 series.
- STM32H7P series.

## Backward compatibility

- None

## Dependencies

- STM32C5xx HAL Drivers V2.2.0
- STM32G5xx HAL Drivers V2.0.0
- STM32V8xx HAL Drivers V2.1.0-beta.1.0
- STM32H7Pxx HAL Drivers V2.0.0
- FreeRTOS SW Pack V2.0.0 (required when selecting RTOS mode)
- FileX SW Pack V2.0.0 (required when selecting MSC Host class)

</div>
:::

::: {.collapse}
<input type="checkbox" id="collapse-section-2.2.0" aria-hidden="true">
<label for="collapse-section-2.2.0" aria-hidden="true">__2.2.0 / 21-September-2026__</label>
<div>

## Main changes
- Official release of **USBX SW Pack**.\
- Miscellaneous update of .config files.
- This pack is based on [**USBX V6.5.1 version**](https://github.com/eclipse-threadx/usbx/releases/tag/v6.5.1.202602_rel)\
\

## Contents
- USBX full stack support (device and host classes), for both bare‑metal and RTOS, with STM32 PCD/HCD integration and USB device descriptor management.

## Known limitations

- **Host MSC:**
With FreeRTOS SW Pack V2.2.0, unplugging an MSC device while it is being accessed can trigger
a race during device removal and cause a FreeRTOS assertion.
The fix is planned for a future release.

Recommendation for the current release:
Avoid unplugging the MSC device during active USB transfers.

## Development toolchains and compilers

- IAR Embedded Workbench for ARM (EWARM) toolchain V9.60.3 + ST-LINK
- MDK-ARM Keil uVision V5.42
- STM32CubeIDE for Visual Studio Code (GCC13 compiler)

## Supported devices and boards

- STM32C5 series.
- STM32G5 series.
- STM32V8 series.
- STM32H7P series.

## Backward compatibility

- None

## Dependencies

- STM32C5xx HAL Drivers V2.0.0
- STM32G5xx HAL Drivers V2.0.0
- STM32V8xx HAL Drivers V2.0.0
- STM32H7Pxx HAL Drivers V2.0.0
- FreeRTOS SW Pack V2.0.0 (required when selecting RTOS mode)
- FileX SW Pack V2.0.0 (required when selecting MSC Host class)

</div>
:::

::: {.collapse}
<input type="checkbox" id="collapse-section-2.1.0" aria-hidden="true">
<label for="collapse-section-2.1.0" aria-hidden="true">__2.1.0 / 12-June-2026__</label>
<div>

## Main changes
- Official release of **USBX SW Pack**.\
- Miscellaneous update of .config files.
- This pack is based on [**USBX V6.5.0 version**](https://github.com/eclipse-threadx/usbx/releases/tag/v6.5.0.202601_rel)\
\

## Contents
- USBX full stack support (device and host classes), for both bare‑metal and RTOS, with STM32 PCD/HCD integration and USB device descriptor management.

## Known limitations

- None

## Development toolchains and compilers

- IAR Embedded Workbench for ARM (EWARM) toolchain V9.60.3 + ST-LINK
- MDK-ARM Keil uVision V5.42
- STM32CubeIDE for Visual Studio Code (GCC13 compiler)

## Supported devices and boards

- STM32C5 series.

## Backward compatibility

- None

## Dependencies

- STM32C5xx HAL Drivers V2.0.0
- FreeRTOS SW Pack V2.0.0 (required when selecting RTOS mode)
- FileX SW Pack V2.0.0 (required when selecting MSC Host class)

</div>
:::

::: {.collapse}
<input type="checkbox" id="collapse-section-2.0.0" aria-hidden="true">
<label for="collapse-section-2.0.0" aria-hidden="true">__2.0.0 / 06-March-2026__</label>
<div>

## Main changes
First Official release of **USBX SW Pack**.\
This pack is based on [**USBX V6.4.3 version**](https://github.com/eclipse-threadx/usbx/releases/tag/v6.4.3.202503_rel)
\

## Contents
- USBX full stack support (device and host classes), for both bare‑metal and RTOS, with STM32 PCD/HCD integration and USB device descriptor management.

## Known limitations

- None

## Development toolchains and compilers

- IAR Embedded Workbench for ARM (EWARM) toolchain V9.60.3 + ST-LINK
- MDK-ARM Keil uVision V5.42
- STM32CubeIDE for Visual Studio Code (GCC13 compiler)

## Supported devices and boards

- STM32C5 series.

## Backward compatibility

- None

## Dependencies

- STM32C5xx HAL Drivers V2.0.0
- FreeRTOS SW Pack V2.0.0 (required when selecting RTOS mode)
- FileX SW Pack V2.0.0 (required when selecting MSC Host class)

</div>
:::

:::
:::

<footer class="sticky">
::: {.columns}
::: {.column width="95%"}
For complete documentation on STM32 microcontrollers,
visit: [www.st.com/stm32](http://www.st.com/stm32)
:::
:::

This release note uses up to date web standards and, for this reason, should not be opened with Internet Explorer but preferably with popular browsers such as Google Chrome, Mozilla Firefox, Opera or Microsoft Edge.
</footer>
