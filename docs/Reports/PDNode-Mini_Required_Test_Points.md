# PDNode-Mini - Mandatory Test-Point Access List
**Companion to:** DMT-HW-PDNM-TSTP-V100  
**Schematic:** DMT-HW-PDNM-SCH-V100  
**PCB:** DMT-HW-PDNM-PCB-V100

`PAD`: dedicated labeled PCB pad; `PROBE`: probe an existing component pad; `CONNECTOR`: test via connector. Each row is an individual single-net test point.

## Reset, MCU, storage
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP301 | `MCU_nRST` | IC2 nRST / IC30 NRST | Combined MCU reset supervisor | PAD |
| TP302 | `nRST` | SW1 / J1 pin 10 | Manual and system reset source | PAD |
| TP303 | `ETH_nRST_MCU` | IC30 PB0 / T2 gate drive | MCU PHY-reset request | PAD |
| TP304 | `TCA_RST` | IC30 PC14 output | TCA reset request | PAD |
| TP305 | `MCP_RESET` | IC30 PB5 output | MCP reset request | PAD |
| TP306 | `HEARTBEAT` | IC30 PA8 / T1 gate | Run indication | PAD |
| TP307 | `VCC2` | IC2 pin 4 | Supervisor secondary supply monitor input | PAD |
| TP308 | `RSTIN` | IC2 pin 5 | Supervisor manual reset input | PAD |
| TP402 | `ETH_nRST` | IC4 output / IC5 nRST | Final Ethernet PHY reset | PAD |
| TP702 | `TCA_nRST` | IC14 output / IC11 RESET | Physical TCA9548 reset | PAD |
| TP703 | `MCP_nRST` | IC15 output / IC13 RESET | Physical MCP23017 reset | PAD |

## Power and reference
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP401 | `+1V2` | KSZ8081 VDD_1V2 / C19 | PHY internal-core supply | PAD |
| TP701 | `ADC_24V` | R79/R80 midpoint / mux I12 | 24 V divider before MUX | PAD |
| TP1301 | `+24V_IN` | J10 input contact | Input before fuse | PAD |
| TP1302 | `+24V_FUSED` | F1 output / C170+ | Fuse continuity and input ramp | PAD |
| TP1303 | `+24V` | R196/R197 load-side Kelvin node | Actual distributed bus after input shunt | PAD |
| TP1304 | `GND` | Dedicated nearby power GND | DMM/scope return reference | PAD |
| TP1305 | `+3.3V` | C176+ / L7 output | MCU, I/O and I2C supply | PAD |
| TP1306 | `+5V` | C187+ / L8 output | CAN transceiver and USB-A supply | PAD |
| TP1307 | `+2V5` | IC25 LM4050 cathode | Reference precursor, nominal 2.5 V | PAD |
| TP1308 | `+1V25_REF` | IC27B output / IC26 REF | Current measurement offset reference | PAD |
| TP1309 | `PG_3V3` | IC23 PGOOD / R192 | 3.3 V good state | PAD |
| TP1310 | `PG_5V` | IC28 PGOOD / R212 | 5 V good state | PAD |
| TP1311 | `PGOOD_COMBINED` | IC24 output / R198 | Combined power-ready condition | PAD |
| TP1312 | `SW3V3` | IC23 LX side of L7 | Buck switching frequency; no long probe stub | PAD |
| TP1313 | `SW5V` | IC28 LX side of L8 | Buck switching frequency; no long probe stub | PAD |
| TP1314 | `ADC_CURR_IN` | R210 output / MCU PE9 | Input current readout baseline | PAD |
| TP1315 | `ADC_VREF_IN` | R211 output / MCU PE8 | ADC current-reference channel | PAD |

## Ethernet
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP403 | `ETH_MDC` | IC5 pin 11 / IC30 PC1 | MDIO management clock | PAD |
| TP404 | `ETH_MDIO` | IC5 pin 10 / IC30 PA2 | Management bidirectional data | PAD |
| TP405 | `ETH_nINT` | IC5 INTRP / IC30 PA15 | PHY interrupt line | PAD |
| TP406 | `PHY_LINK_LED` | T3 gate / IC30 PB1 | Link-LED indication input | PAD |

## Management USB
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP501 | `VBUS_USBC` | J3 VBUS / C26 | USB-C device attachment supply | PAD |
| TP502 | `ADC_VBUS_MGMT` | R47/R48 node / MCU PE13 | USB device VBUS detect voltage | PAD |
| TP503 | `nUSB_MGMT_ATTACHED` | T4 drain / IC7 SEL / IC6 EN | USB host/device automatic mode select | PAD |
| TP504 | `VBUS_USBA` | USB1 VBUS / C25+ | Host-port output VBUS | PAD |
| TP505 | `FAULT_HOST` | IC6 FAULTn / IC30 PD10 | USB host switch fault output | PAD |

## CAN
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP601 | `CAN_TX` | IC30 PB9 / R57 | MCU FDCAN transmitted logic | PAD |
| TP602 | `CAN_RX` | IC30 PB8 / R56 | MCU FDCAN received logic | PAD |
| TP603 | `IC_CAN_P` | IC8 CANH before L2 | Transceiver differential waveform | PAD |
| TP604 | `IC_CAN_N` | IC8 CANL before L2 | Transceiver differential waveform | PAD |
| TP605 | `CAN_TERMINATION` | IC30 PE5 / T5 control | Termination actuator command | PAD |
| TP606 | `TERM` | IC9 CPC1019N input | Solid-state termination activation | PAD |
| TP607 | `V_CAN_ENABLE` | IC30 PD13 / T12 gate | Optional CAN supply enable | PAD |
| TP608 | `V_CAN` | J11 pin 8 / R226 output | Optional CAN 24 V output | PAD |
| TP609 | `ADC_CURR_CAN` | IC29 output / MCU PE15 | CAN supply current-sense offset | PAD |
| TP610 | `CAN_LINKDET/PWREN` | IC30 PD14 / T10 / T5 | CAN status/indicator drive | PAD |

## I2C and per-port control
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP704 | `I2C_SCL` | IC11 SCL / J5 upstream | Main I2C transaction | PAD |
| TP705 | `I2C_SDA` | IC11 SDA / J5 upstream | Main I2C transaction | PAD |
| TP706 | `I2C_SCL_PORT1` | IC11 CH0 / SC87580 pin 10 | Isolated PD-bus pair | PAD |
| TP707 | `I2C_SDA_PORT1` | IC11 CH0 / SC87580 pin 9 | Isolated PD-bus pair | PAD |
| TP714 | `ENABLE_PORT1` | IC13 GPB0 / PD EN input | Per-PD enable state | PAD |
| TP715 | `ENABLE_PORT2` | IC13 GPB1 / PD EN input | Per-PD enable state | PAD |
| TP716 | `ENABLE_PORT3` | IC13 GPB2 / PD EN input | Per-PD enable state | PAD |
| TP717 | `ENABLE_PORT4` | IC13 GPB3 / PD EN input | Per-PD enable state | PAD |
| TP718 | `MUX_EN` | IC13 GPA3 / IC12 E | Analog mux enable | PAD |
| TP719 | `MUX_S0` | IC13 GPA7 / IC12 select pin | Analog mux address bit | PAD |
| TP720 | `MUX_S1` | IC13 GPA6 / IC12 select pin | Analog mux address bit | PAD |
| TP721 | `MUX_S2` | IC13 GPA5 / IC12 select pin | Analog mux address bit | PAD |
| TP722 | `MUX_S3` | IC13 GPA4 / IC12 select pin | Analog mux address bit | PAD |
| TP723 | `PDB_ADC` | IC10 buffer output / MCU PE14 | Selected analog sample to MCU | PAD |

## USB-C PD Port1 dedicated pads
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP801 | `VIN_PORT1` | IC16 VIN / T6 drain | PD controller input voltage | PAD |
| TP802 | `VCC_PORT1` | IC16 pin18 / C57 | Internal VCC rail | PAD |
| TP803 | `VBUS_PD_PORT1` | J6 VBUS / C69 | USB-C output voltage | PAD |
| TP804 | `VBUS_VMON_PORT1` | R100/R101 | Sensed VBUS divider | PAD |
| TP805 | `NTC1_PORT1` | IC16 GPIO1 via divider | Thermal-sense node | PAD |
| TP806 | `NTC2_PORT1` | IC16 GPIO2 via divider | Thermal-sense node | PAD |
| TP807 | `ISENS+_PORT1` | R93 + side Kelvin pad | Zero-load shunt voltage | PAD |
| TP808 | `ISENS-_PORT1` | R93 - side Kelvin pad | Zero-load shunt voltage | PAD |
| TP809 | `ENABLE_PD_PORT1` | IC16 pin 13 / R87 | Individual IC enable after series link | PAD |
| TP810 | `SW1_PORT1` | L3 switching-side pad A | Buck-boost switch node; diagnostic only | PAD |
| TP811 | `SW2_PORT1` | L3 switching-side pad B | Buck-boost switch node; diagnostic only | PAD |

## USB-A outputs and monitoring
| TP | Net/group | Physical access proposal | Purpose | Type |
|---|---|---|---|---|
| TP1201 | `EN_PORT1` | IC20 EN | USB-A switch enable input | PAD |
| TP1202 | `EN_PORT2` | IC21 EN | USB-A switch enable input | PAD |
| TP1203 | `FAULT_PORT1` | IC20 FAULTn | USB-A fault output | PAD |
| TP1204 | `FAULT_PORT2` | IC21 FAULTn | USB-A fault output | PAD |
| TP1205 | `VBUS_USBP1` | IC20 OUT / C162 | USB-A switch supply before shunt | PAD |
| TP1206 | `VBUS_USBP2` | IC21 OUT / C163 | USB-A switch supply before shunt | PAD |
| TP1207 | `PAC_SMCLK` | IC22 pin 9 | SMBus device traffic | PAD |
| TP1208 | `PAC_SMDAT` | IC22 pin 8 | SMBus device traffic | PAD |
| TP1209 | `PAC_ALERT` | IC22 ALERTn / IC30 PD5 | Power monitor alert | PAD |
| TP1210 | `I_PORT1_P` | R183 + side Kelvin sense | PAC1720 differential sense | PAD |
| TP1211 | `I_PORT1_N` | R183 - side Kelvin sense | PAC1720 differential sense | PAD |

**Total:** 83 individual TP entries.
