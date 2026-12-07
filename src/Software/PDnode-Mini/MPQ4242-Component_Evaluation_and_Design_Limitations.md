## MPQ4242 - Component Evaluation and Design Limitations

The MPQ4242 from Monolithic Power Systems integrates a four-switch synchronous buck-boost converter, a USB Power Delivery 3.0 controller with PPS support, configurable protection mechanisms and an I2C slave interface in a 4mm x 5mm QFN-22 package.

The device provides a high level of functional integration, making it an attractive candidate for compact, digitally managed USB-C power distribution systems.

However, several architectural, configurational and documentation-related limitations were identified during the development and hardware validation of PDNode-Mini. These limitations directly affected the system architecture, hardware implementation, firmware complexity, diagnostic capabilities and development effort.

### Advertised Specifications and Effective Operating Range

The MPQ4242 datasheet specifies the following recommended operating conditions on page 7:

| Parameter | Specification |
|---|---:|
| Input voltage | 4.8V to 36V |
| Output voltage | 3.3V to 22.5V |
| Output current | 5A |
| Peak output power | 100W |
| Operating junction temperature | -40°C to +150°C |

However, the advertised input voltage range does not apply equally to all ordering variants.

The MPQ4242GVE-0001-AEC1-P used in the PDNode-Mini prototype includes factory-enabled input over-voltage protection with the following electrical characteristics, specified on page 8:

| Parameter | Minimum | Typical | Maximum |
|---|---:|---:|---:|
| Input OVP threshold | 21.4V | 22.4V | 23.4V |
| Input OVP recovery hysteresis | - | 2V | - |

The resulting nominal recovery threshold is 20.4V.

According to the input over-voltage protection description on page 24:

- The MPQ4242-0000 has input OVP disabled.
- The MPQ4242-0001 has input OVP enabled.
- Input OVP configuration is controlled by OTP trimming.

The `VIN_OVP` configuration is listed in the OTP configuration table on page 57 but is not exposed as a writable parameter in the documented I2C register map.

Consequently, a nominal 24V supply exceeds even the maximum specified OVP threshold of the MPQ4242-0001.

This restriction required the nominal input voltage of the PDNode-Mini prototype to be reduced from 24V to 18V.

Although the restriction is documented, the distinction between the general device operating range and the effective operating range of individual ordering variants is not prominently presented alongside the advertised specifications.

For system-level hardware design, this represents a significant limitation. Input voltage compatibility is a fundamental component selection criterion and should be explicitly associated with each available ordering variant.

### Factory-Programmed Configuration and Runtime Flexibility

The MPQ4242 relies extensively on One-Time Programmable (OTP) memory for its factory configuration.

The ordering information on page 3 identifies the following variants:

| Ordering variant | Factory PD configuration | OTP programming |
|---|---:|---|
| MPQ4242GVE-0000-AEC1 | 60W | Programmable once |
| MPQ4242GVE-0001-AEC1 | 45W | Cannot be reprogrammed |
| MPQ4242GVE-xxxx-AEC1 | Custom | Factory-specific configuration |

Custom configuration identifiers require coordination with an MPS Field Application Engineer.

The OTP programming mechanism is associated with register `0x2F[7]`, `OTP_PROGRAM`. According to page 49, programming requires a password, a 12V input supply, the MPQ4242-0000 variant and an unprogrammed OTP page.

The MPQ4242-0001 used in PDNode-Mini therefore cannot be permanently reconfigured through this mechanism.

The OTP configuration includes parameters associated with:

- Default USB Power Delivery capabilities.
- Input voltage protection.
- Current-sense resistor configuration.
- Switching frequency and operating mode.
- Current-limiting behaviour.
- Thermal power management.
- GPIO functionality.
- Power-sharing behaviour.
- Output voltage compensation.
- I2C addressing.

Several of these parameters can be overridden through the runtime I2C interface. However, OTP configurability does not necessarily imply runtime configurability.

Two particularly relevant examples are:

| Parameter | OTP configurable | Documented runtime configuration |
|---|---|---|
| `VIN_OVP` | Yes | No |
| `RSENS` | Yes | No |
| PDO configuration | Yes | Yes |
| Switching frequency | Yes | Yes |
| GPIO functionality | Yes | Yes |
| Output current limit | Runtime adjustable | Yes |

The `RSENS` setting defines the current-sense resistor configuration. Page 57 identifies the documented default as 10mΩ.

In contrast to the SC87580Q, where register `0x1F[0]` provides current-sense resistor selection, the corresponding bit in the MPQ4242 is explicitly reserved, as documented on page 45.

This prevents the host firmware from directly modifying the internal current-sense configuration through the documented register interface.

The resulting dependencies between ordering variants, component availability, hardware implementation and firmware configuration reduce engineering flexibility.

OTP-based defaults are beneficial for standalone and high-volume applications. However, restricting fundamental electrical configuration parameters to OTP introduces additional constraints for programmable power management systems.

### Runtime Power Delivery Configuration

The factory-programmed power profile of the MPQ4242-0001 is rated at 45W.

The device exposes seven configurable PDO entries through registers `0x00` to `0x15`, allowing the firmware to modify the advertised fixed PDO and PPS capabilities during operation.

Register `0x1E[7]`, `SEND_SRC_CAP`, allows the host to request transmission of updated source capabilities.

An additional configuration dependency is the internal digital clock. Register `0x39`, `CLK_ON`, must be used to enable the digital clock before modifying registers when the clock is inactive.

Direct control of the converter output voltage and current limit also depends on the selected control mode.

| Register | Function |
|---|---|
| `0x1A`, `0x1B` | Output voltage setpoint, 10mV resolution |
| `0x1C[6:0]` | Output current limit, 50mA resolution |
| `0x1D[0]` | Application of voltage and current setpoints |
| `0x1F[1]` | Selection of host-controlled output regulation |

When `I2C_CTL_VOUT_EN` is disabled, the internal PD engine controls the converter rather than the host-programmed voltage and current setpoints.

PDNode-Mini implements runtime PDO configuration to avoid relying exclusively on the factory-programmed 45W profile.

However, the ability to configure a 100W PDO must not be interpreted as verification of continuous 100W operation. The manufacturer specifies 100W as peak output power, and operation above the factory-configured 45W rating requires additional electrical and thermal validation.

### Current Measurement and Digital Telemetry

The MPQ4242 internally senses output current for constant-current regulation, over-current protection and associated control functions.

The documented I2C register map, covering addresses `0x00` to `0x39`, does not expose actual measured output current or output voltage.

The following registers provide configuration or negotiation information rather than electrical measurements:

| Register | Parameter | Resolution |
|---|---|---|
| `0x1A`, `0x1B` | Output voltage setpoint | 10mV |
| `0x1C` | Output current limit | 50mA |
| `0x32` | PD contract power | 0.5W |
| `0x36` | Maximum requested operating current | 20mA |

The `MAX_REQ_CUR` register is additionally subject to validity conditions associated with the sink request, including the MISMATCH flag, GIVEBACK flag and selected PDO type.

The `CONTRACT_POWER` register also returns 7.5W or 15W in the absence of an established PD contract, depending on the Type-C pull-up configuration.

Consequently, none of these registers can be used as a substitute for actual electrical measurements.

#### Analog Current Monitor Output

The MPQ4242 provides an analog current monitor function through GPIO1, pin 20.

The function is selected by configuring `0x1F[7:5]` to `0b111`.

According to the current monitor description on page 27, the output voltage is determined by:

`V_IMON = 27.5 x I_OUT x R_SENS`

With the documented 10mΩ sense resistor configuration, this results in a nominal sensitivity of 275mV/A.

| Output current | Nominal IMON voltage |
|---:|---:|
| 0.2A | 55mV |
| 0.5A | 137.5mV |
| 1A | 275mV |
| 2A | 550mV |
| 3A | 825mV |
| 4A | 1100mV |
| 5A | 1375mV |

The manufacturer specifies the following additional limitations and application requirements:

- Minimum recognizable load current: 200mA.
- Recommended output filter: 4.7kΩ and 4.7nF.
- In automatic PFM/PWM mode, normal IMON operation requires continuous conduction mode.

The resulting telemetry architecture introduces several limitations.

First, the host requires an analog acquisition channel despite the presence of a digital communication interface.

Second, currents below 200mA cannot be reliably characterized using the documented IMON capability.

Third, selecting IMON consumes GPIO1, preventing simultaneous use of its alternative functions, including hardware fault indication, NTC2 monitoring, power sharing and ground short-to-battery protection control.

For a remotely managed and instrumented power distribution system, these restrictions increase hardware complexity and reduce measurement flexibility.

The device already contains an analog current-sensing circuit, but the absence of a digital conversion and readback mechanism transfers the measurement acquisition requirements to the host system.


### Thermal Monitoring and Temperature Telemetry

The MPQ4242 incorporates internal die temperature sensing and supports two external NTC thermistors through its configurable GPIO interfaces.

The device provides two programmable over-temperature warning thresholds (OTW1 and OTW2), an over-temperature shutdown threshold and autonomous thermal power derating.

According to the MPQ4242 datasheet, pages 42, 43 and 48, the following thermal protection parameters are configurable through the I2C interface:

| Register | Parameter | Configurable thresholds | Default |
|---|---|---|---|
| `0x19[5:3]` | OTW1_THRESHOLD | 105°C to 165°C, 10°C steps | 135°C |
| `0x2D[3:1]` | OTW2_THRESHOLD | 105°C to 165°C, 10°C steps | 155°C |
| `0x19[2:0]` | OTP_THRESHOLD | 155°C, 165°C, 175°C, 185°C | 175°C |

All three internal thermal protection thresholds have a recovery hysteresis of 20°C. Both OTW functions can also be disabled individually.

The listed default values correspond to the MPQ4242-0000 configuration and are not necessarily identical to those of other ordering variants.

Following an OTW event, the controller autonomously reduces the available PD power according to the configured power derating parameters. Recovery to the normal PD power rating is delayed by 16 seconds after the OTW condition has been removed.

#### Available Thermal Diagnostic Information

Despite the integrated temperature sensing capabilities, the documented I2C register interface provides only threshold-based status information.

| Register | Field | Diagnostic information |
|---|---|---|
| `0x30[6]` | NTC2_ENTER | External NTC2 threshold event |
| `0x30[3]` | FAULT | Combined protection event, including thermal shutdown |
| `0x30[0]` | NTC_ENTER | External NTC threshold event |
| `0x31[5]` | OTW1 | First internal thermal warning |
| `0x31[4]` | OTW2 | Second internal thermal warning |

Neither the actual internal junction temperature nor the measured voltage of either external NTC input is exposed through the documented register interface.

Furthermore, thermal shutdown is reported through the generic FAULT bit rather than through a dedicated over-temperature shutdown indicator.

#### System-Level Limitations

The absence of quantitative temperature telemetry prevents the host firmware from implementing several advanced thermal management functions using the controller's integrated sensors:

- Continuous temperature monitoring.
- Temperature trend analysis and historical logging.
- Predictive thermal power derating.
- Temperature-dependent cooling control.
- Thermal comparison between individual PD channels.
- Quantitative thermal diagnostics during hardware validation.

Although the controller can autonomously respond to excessive temperatures, the host cannot independently evaluate the thermal operating conditions leading to these events.

Implementing these functions requires additional temperature sensors or independent acquisition of external thermistor signals, despite the existing thermal sensing circuitry within the MPQ4242.

### Overall Telemetry Limitations

The absence of temperature readback further emphasizes the limitations of the MPQ4242 as a digitally managed power conversion device.

| Electrical quantity | Internal sensing | Digital measurement readback |
|---|---|---|
| Output voltage | Yes | Not available |
| Output current | Yes | Not available |
| Output power | Derived from voltage and current | Not available |
| Input voltage | Yes | Not available |
| Junction temperature | Yes | Not available |
| External NTC temperature | Yes, threshold detection | Not available |

The integrated I2C interface primarily provides configuration, negotiation information and threshold-based diagnostic indications rather than actual measurement telemetry.

For intelligent power distribution systems such as PDNode-Mini, this distinction is particularly significant. Autonomous protection mechanisms provide essential operational safeguards but cannot replace continuous, quantitative monitoring.

Consequently, a considerable portion of the measurement architecture must be implemented externally, reducing the system-level benefits of the controller's high functional integration.



### Impact on PDNode-Mini Measurement Architecture

Due to the absence of digital voltage, current and temperature telemetry, PDNode-Mini must maintain a strict distinction between:

- Configured operating setpoints.
- Advertised source capabilities.
- Negotiated PD contracts.
- Actual electrical measurements.
- Thermal protection states.
- Actual temperature measurements.

Hardware revision 1.0.0 provides independent output voltage measurement through the STM32 ADC subsystem.

Actual per-port USB-C current, power and temperature measurements are not available on this hardware revision.

The management interfaces explicitly identify unavailable measurement quantities rather than displaying configured current limits or negotiated contract values as measured electrical quantities.

Hardware revision 1.1.0 introduces independent current acquisition circuitry for all four USB-C PD outputs, using INA190A1IDCK current-sense amplifiers connected to the existing low-side Kelvin shunts. This enables actual current measurement and output power calculation while preserving both external NTC protection functions of the PD controller.

Quantitative temperature monitoring remains unavailable and would require additional independent measurement circuitry.

Digital measurement registers would eliminate the need for host-side analog acquisition of these quantities and reduce the associated component count, calibration, PCB routing and firmware requirements.

### Fault Reporting and Diagnostic Capabilities

The MPQ4242 provides three principal status registers relevant to port operation and fault diagnosis.

| Register | Name | Access behaviour |
|---|---|---|
| `0x30` | `STATUS1` | Read-only, clear-on-read |
| `0x31` | `STATUS2` | Read-only, clear-on-read |
| `0x32` | `STATUS3` | Read-only, non-latching |

The primary fault indication is located in `STATUS1[3]`.

This single bit represents multiple protection conditions:

- Over-current protection.
- Over-temperature protection.
- Ground, DP, DM or CC short-to-battery conditions.

Additional information is available through the following status bits:

| Register field | Diagnostic information |
|---|---|
| `0x30[6]` | NTC2 event |
| `0x30[4]` | Short-to-battery condition |
| `0x30[1]` | Constant-current regulation active |
| `0x30[0]` | NTC event |
| `0x31[7:6]` | Input voltage reduction thresholds |
| `0x31[5:4]` | Thermal warning states |

While these fields provide additional context, they do not expose the electrical quantities responsible for the protection event.

The clear-on-read behaviour also requires centralized register acquisition and software-side preservation of fault information. Independent diagnostic interfaces cannot repeatedly access these registers without potentially consuming information required by other firmware services.

During PDNode-Mini hardware bring-up, protection events were repeatedly observed with both a CH224K-based PD trigger module without an external load and a Raspberry Pi 5.

The recorded status registers included:

| Register | Recorded value |
|---|---|
| `STATUS1 (0x30)` | `0xAE` |
| `STATUS2 (0x31)` | `0x00` |
| `STATUS3 (0x32)` | `0x1E` |

The status information indicated attachment, a fault event and active constant-current regulation, without an established PD contract.

The register interface did not provide the actual measured current that triggered the protection mechanism.

The root cause was subsequently identified in the external current-sense implementation. The installed two-terminal resistor did not provide the required electrical contact to the independent sensing pads of the four-terminal Kelvin footprint.

Replacement of the affected current-sense resistor restored PD port operation.

This was a hardware implementation error rather than a defect of the MPQ4242. Nevertheless, the absence of quantitative diagnostic telemetry increased the effort required to isolate the fault.

Dedicated fault-cause registers and measured electrical quantities would significantly improve automated fault isolation and hardware validation.

### Documentation and Ordering-Variant Transparency

The MPQ4242 datasheet contains the information required to identify several of the limitations described in this evaluation. However, relevant information is distributed across multiple sections:

| Datasheet section | Page |
|---|---:|
| General features | 1 |
| Ordering information | 3 |
| Recommended operating conditions | 7 |
| Input OVP electrical characteristics | 8 |
| Input OVP operating behaviour | 24 |
| Analog current monitor | 27 |
| I2C register map | 33-35 |
| Runtime register descriptions | 36-52 |
| OTP configuration table | 56-57 |

The register descriptions additionally state that their default values are based on the MPQ4242-0000 variant.

These values therefore cannot automatically be treated as the factory defaults of the MPQ4242-0001 or other ordering variants.

This requires the engineer to distinguish between general silicon capabilities, variant-specific OTP settings, documented runtime parameters and values controlled by the internal PD state machine.

A consolidated ordering-variant configuration table would considerably improve the transparency of component selection.

Such a table should identify the effective input voltage restrictions, factory power profiles, protection configuration, current-sense configuration and runtime override capabilities for every standard ordering variant.

### Impact on PDNode-Mini Development

The identified limitations resulted in the following project-specific consequences:

- Reduction of the nominal prototype input voltage from 24V to 18V due to the factory-enabled 22.4V typical input OVP threshold.
- Implementation of runtime PD profile configuration to override the factory 45W configuration.
- Additional firmware logic for digital clock activation and control-mode management.
- Hardware dependency on the factory-programmed current-sense resistor configuration.
- Implementation of independent output voltage acquisition.
- Introduction of four independent current-sense amplifiers in hardware revision 1.1.0.
- Additional analog signal routing, acquisition and calibration requirements.
- Absence of quantitative internal junction and external NTC temperature measurements.
- Reliance on threshold-based thermal protection indications instead of continuous temperature telemetry.
- Centralized handling and preservation of clear-on-read status registers.
- Extended fault logging and diagnostic functionality.
- Increased hardware bring-up and fault isolation effort.
- Additional electrical and thermal validation requirements for operation beyond the factory-configured power rating.

These limitations were addressed wherever possible through hardware design decisions and firmware implementation. Remaining restrictions are explicitly documented as limitations of the corresponding hardware revision.

### Overall Assessment

The MPQ4242 provides a high level of functional integration and represents a technically attractive solution for compact USB-C power conversion.

However, functional integration does not necessarily translate into reduced system-level complexity.

The combination of factory-dependent electrical restrictions, limited runtime configurability, analog-only current monitoring, absent temperature telemetry and insufficient quantitative diagnostic information transfers a considerable portion of the implementation complexity to external circuitry, host firmware and hardware validation.

Despite incorporating voltage, current and temperature sensing for internal regulation and protection, the device does not expose any of these quantities as actual measured values through its documented I2C register interface.

As a result, the MPQ4242 functions primarily as a digitally configurable, autonomously protected power converter rather than a fully instrumented digital power management device.

For standalone automotive charging applications, factory-programmed operating profiles and autonomous protection mechanisms may represent a suitable design approach.

For software-defined, remotely managed and instrumented power distribution systems such as PDNode-Mini, comprehensive runtime configuration and quantitative measurement telemetry are considerably more important.

The most relevant improvements for future devices of this category would be:

- Runtime configuration of input protection parameters.
- Runtime configuration of current-sense resistor scaling.
- Digital input and output voltage measurement registers.
- Digital output current measurement registers.
- Internal junction temperature readback.
- External NTC measurement readback.
- Individually identifiable protection events.
- Dedicated measurement and fault-history registers.
- Explicit documentation of ordering-variant restrictions.
- Clear separation between factory defaults, runtime setpoints, negotiated operating parameters and measured electrical quantities.

The development of PDNode-Mini demonstrates that the absence of accessible measurement telemetry can directly influence hardware architecture, component count, PCB routing, firmware complexity and validation effort, even when the underlying power conversion device already incorporates the necessary sensing functions for autonomous operation.

The MPQ4242 remains a capable integrated power conversion device. Its primary limitations in the PDNode-Mini application are not related to the converter topology itself, but to configuration flexibility, the absence of quantitative electrical and thermal telemetry, diagnostic visibility and the transparency of variant-specific operating restrictions.

### References

[1] Monolithic Power Systems, MPQ4242 - 5A, 36V, Fully Integrated USB PD Solution with Integrated Buck-Boost Converter, AEC-Q100 Qualified, Datasheet Rev. 1.0, June 10, 2022.

https://www.monolithicpower.com/en/documentview/productdocument/index/version/2/document_type/Datasheet/lang/en/sku/MPQ4242GVE-AEC1/document_id/11470/

[2] Southchip Semiconductor, SC87580Q Datasheet, Rev. 1.0.1, April 2025, register CTL_SYS2, address 0x1F.

[3] PDNode-Mini hardware bring-up measurements and firmware diagnostic logs, hardware revision 1.0.0.