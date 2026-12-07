/**
 * @file    CONFIG.h
 * @brief   PDnode-Mini bring-up / reachability test - global configuration.
 *
 * All board parameters, bus settings, device addresses, expected IDs and test
 * switches live here, grouped by component. Pin assignments are taken from the
 * PDNode-Mini 1.0.0 schematic (src/HardwareDesign/PDNode_Mini/1.0.0).
 *
 * Pin macros expand to HAL2 identifiers (HAL_GPIOx / HAL_GPIO_PIN_n / HAL_GPIO_AF_n),
 * so include "stm32_hal.h" before using them.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ============================================================================
 * 1. Firmware identity
 * ==========================================================================*/
#define CFG_FW_NAME                     "PDnode-Mini Bring-Up Test"
#define CFG_FW_VERSION                  "1.0.0"
#define CFG_BOARD_NAME                  "PDNode-Mini 1.0.0"

/* ============================================================================
 * 2. Test selection (1 = run, 0 = skip)
 * ==========================================================================*/
#define CFG_TEST_MCU_ENABLE             1
#define CFG_TEST_EXT_FLASH_ENABLE       1
#define CFG_TEST_EEPROM_ENABLE          1
#define CFG_TEST_MCP23017_ENABLE        1
#define CFG_TEST_TCA9548A_ENABLE        1
#define CFG_TEST_PD_CTRL_ENABLE         1   /* needs TCA9548A test enabled */
#define CFG_TEST_PAC1720_ENABLE         1
#define CFG_TEST_ETH_PHY_ENABLE         1
#define CFG_TEST_CAN_ENABLE             1

/* ============================================================================
 * 3. System clock (HSIS 144 MHz, no HSE fitted on the board)
 * ==========================================================================*/
#define CFG_SYSCLK_HZ                   144000000UL
#define CFG_PSI_OUT_HZ                  100000000UL /* PSIS/PSIK, Ethernet kernel clock */

/* ============================================================================
 * 4. USB CDC console (USB_DRD_FS on PA11/PA12, routed to USB-C by FSUSB42 mux)
 * ==========================================================================*/
#define CFG_USB_VID                     0x0483U     /* STMicroelectronics */
#define CFG_USB_PID                     0x5740U     /* Virtual COM Port   */
#define CFG_USB_BCD_DEVICE              0x0100U
#define CFG_USB_MANUFACTURER_STR        "DvidMakesThings"
#define CFG_USB_PRODUCT_STR             "PDnode-Mini Bring-Up Test"
#define CFG_USB_MAX_POWER_MA            100U
#define CFG_USB_IRQ_PRIORITY            5U
#define CFG_USB_CRS_ENABLE              1           /* trim HSI144 from USB SOF */
#define CFG_CDC_TX_BUFFER_SIZE          2048U       /* must be a power of 2 */
#define CFG_CDC_RX_BUFFER_SIZE          256U        /* must be a power of 2 */
#define CFG_CDC_WRITE_TIMEOUT_MS        200U
#define CFG_REPORT_BUFFER_SIZE          32768U      /* four complete mux scans plus PHY diagnostics */
#define CFG_REPORT_EXTRA_BUFFER_SIZE    24576U      /* four mux channels, every probed address */
#define CFG_CONSOLE_RERUN_KEY           'r'         /* re-run tests from terminal */

/* Status input: low when a host is attached to the USB-C management port. */
#define CFG_USB_ATTACHED_PORT           HAL_GPIOD
#define CFG_USB_ATTACHED_PIN            HAL_GPIO_PIN_9

/* ============================================================================
 * 5. MCU self-test (STM32C5A3VGT6, programmed/debugged over SWD by Atmel-ICE)
 * ==========================================================================*/
#define CFG_MCU_EXPECTED_FLASH_KB       1024U       /* "G" = 1 MB */

/* ============================================================================
 * 6. External flash W25Q128JVPIQ on XSPI1 (single-SPI, NCS1)
 *    Pin order: CLK, NCS1, IO0, IO1, IO2, IO3
 * ==========================================================================*/
/* { port, pin, alternate function, pull } - IO2/IO3 pulled up so /WP and /HOLD idle high */
#define CFG_XSPI_PINS                                                   \
  {                                                                     \
    { HAL_GPIOA, HAL_GPIO_PIN_3,  HAL_GPIO_AF_11, HAL_GPIO_PULL_NO },   \
    { HAL_GPIOC, HAL_GPIO_PIN_11, HAL_GPIO_AF_9,  HAL_GPIO_PULL_UP },   \
    { HAL_GPIOC, HAL_GPIO_PIN_3,  HAL_GPIO_AF_9,  HAL_GPIO_PULL_NO },   \
    { HAL_GPIOC, HAL_GPIO_PIN_10, HAL_GPIO_AF_9,  HAL_GPIO_PULL_NO },   \
    { HAL_GPIOC, HAL_GPIO_PIN_2,  HAL_GPIO_AF_9,  HAL_GPIO_PULL_UP },   \
    { HAL_GPIOC, HAL_GPIO_PIN_6,  HAL_GPIO_AF_11, HAL_GPIO_PULL_UP },   \
  }
#define CFG_XSPI_CLK_PRESCALER          7U          /* XSPI clk = HCLK/(N+1) = 18 MHz */
#define CFG_XSPI_TIMEOUT_MS             100U
#define CFG_FLASH_JEDEC_MANUF_ID        0xEFU       /* Winbond          */
#define CFG_FLASH_JEDEC_MEM_TYPE        0x40U       /* W25Q..JV-IQ/JQ   */
#define CFG_FLASH_JEDEC_CAPACITY        0x18U       /* 128 Mbit         */

/* ============================================================================
 * 7. I2C1 - local bus (PB6 SCL / PB7 SDA, AF4, 2.2k pull-ups)
 *    Devices: AT24C256C EEPROM, MCP23017 GPIO expander, TCA9548A I2C mux
 * ==========================================================================*/
#define CFG_I2C1_SCL_PORT               HAL_GPIOB
#define CFG_I2C1_SCL_PIN                HAL_GPIO_PIN_6
#define CFG_I2C1_SDA_PORT               HAL_GPIOB
#define CFG_I2C1_SDA_PIN                HAL_GPIO_PIN_7
#define CFG_I2C1_AF                     HAL_GPIO_AF_4
#define CFG_I2C1_SPEED_HZ               100000UL
#define CFG_I2C_TIMEOUT_MS              25U
#define CFG_I2C_PROBE_TRIALS            3U

/* AT24C256C-XHL-T, A[2:0] = 000 */
#define CFG_EEPROM_I2C_ADDR             0x50U
#define CFG_EEPROM_TEST_MEM_ADDR        0x0000U     /* read-only probe location */
#define CFG_EEPROM_TEST_READ_LEN        16U

/* MCP23017T-E/ML, A[2:0] = 000. ~RESET driven via 74AUP1G97 (IC15): Y = C ? nRST : GND */
#define CFG_MCP23017_I2C_ADDR           0x20U
#define CFG_MCP23017_RST_PORT           HAL_GPIOB   /* MCP_RESET */
#define CFG_MCP23017_RST_PIN            HAL_GPIO_PIN_4
#define CFG_MCP23017_RST_ACTIVE_LEVEL   0           /* MCU level that holds the MCP in reset */

/* TCA9548ARGER, A[2:0] = 000. RESET driven via 74AUP1G97 (IC14): Y = C ? nRST : GND */
#define CFG_TCA9548A_I2C_ADDR           0x70U
#define CFG_TCA9548A_RST_PORT           HAL_GPIOC   /* TCA_RST */
#define CFG_TCA9548A_RST_PIN            HAL_GPIO_PIN_13
#define CFG_TCA9548A_RST_ACTIVE_LEVEL   0           /* MCU level that holds the TCA in reset */
#define CFG_TCA9548A_SCAN_CHANNEL_MASK  0x0FU       /* fitted PD ports: TCA channels 0..3 */
#define CFG_RESET_PULSE_MS              2U
#define CFG_RESET_RECOVERY_MS           5U

/* ============================================================================
 * 8. USB-PD controllers behind TCA9548A channels 0..3 (IC16..IC19)
 *    Powered from +24V VIN. EN is driven by MCP23017 GPB0..3 through 0R.
 *    R88 (and the other ports' VIN pull-ups) are DNP; 10k pulls EN low at reset.
 * ==========================================================================*/
#define CFG_PD_TCA_CHANNEL              0U         /* optional scope-loop channel */
#define CFG_PD_TCA_CHANNEL_MASK         0x0FU       /* all four MPQ4242s now fitted */
#define CFG_PD_I2C_ADDR                 0x61U       /* default for both parts */
#define CFG_PD_ENABLE_MASK             0x0FU       /* GPB0..3; expansion pins unchanged */
#define CFG_PD_STARTUP_MS              500U
#define CFG_MPQ4242_REG_MFR_ID          0x37U
#define CFG_MPQ4242_REG_DEV_ID          0x38U
#define CFG_MPQ4242_MFR_ID              0x09U
#define CFG_MPQ4242_DEV_ID              0x58U

/* ============================================================================
 * 9. I2C2 / SMBus - PAC1720 power monitor (PB10 SCL / PB3 SDA, AF4, 2.2k pull-ups)
 * ==========================================================================*/
#define CFG_I2C2_SCL_PORT               HAL_GPIOB
#define CFG_I2C2_SCL_PIN                HAL_GPIO_PIN_10
#define CFG_I2C2_SDA_PORT               HAL_GPIOB
#define CFG_I2C2_SDA_PIN                HAL_GPIO_PIN_3  /* shared with TDO via R11 (0R), SWD unaffected */
#define CFG_I2C2_AF                     HAL_GPIO_AF_4
#define CFG_I2C2_SPEED_HZ               100000UL    /* SMBus standard speed */
#define CFG_PAC1720_I2C_ADDR            0x4DU       /* ADDR_SEL = 100R to GND (DS Table 5-1) */
#define CFG_PAC1720_REG_PRODUCT_ID      0xFDU
#define CFG_PAC1720_REG_MANUF_ID        0xFEU
#define CFG_PAC1720_REG_REVISION        0xFFU
#define CFG_PAC1720_PRODUCT_ID          0x57U
#define CFG_PAC1720_MANUF_ID            0x5DU

/* ============================================================================
 * 10. Ethernet PHY KSZ8081RNACA (RMII + MDIO on ETH1, 25 MHz crystal, PHY drives 50 MHz REF_CLK)
 * ==========================================================================*/
/* { port, pin, alternate function } : MDC, MDIO, REF_CLK, CRS_DV, RXD0, RXD1, TX_EN, TXD0, TXD1 */
#define CFG_ETH_RMII_PINS                                   \
  {                                                         \
    { HAL_GPIOC, HAL_GPIO_PIN_1,  HAL_GPIO_AF_10 },         \
    { HAL_GPIOA, HAL_GPIO_PIN_2,  HAL_GPIO_AF_10 },         \
    { HAL_GPIOA, HAL_GPIO_PIN_1,  HAL_GPIO_AF_10 },         \
    { HAL_GPIOA, HAL_GPIO_PIN_7,  HAL_GPIO_AF_10 },         \
    { HAL_GPIOC, HAL_GPIO_PIN_4,  HAL_GPIO_AF_12 },         \
    { HAL_GPIOC, HAL_GPIO_PIN_5,  HAL_GPIO_AF_13 },         \
    { HAL_GPIOB, HAL_GPIO_PIN_13, HAL_GPIO_AF_10 },         \
    { HAL_GPIOB, HAL_GPIO_PIN_12, HAL_GPIO_AF_10 },         \
    { HAL_GPIOB, HAL_GPIO_PIN_15, HAL_GPIO_AF_10 },         \
  }
#define CFG_ETH_PHY_ADDR                0U          /* PHYAD[2:0] strapped low */
#define CFG_ETH_PHY_ID1                 0x0022U
#define CFG_ETH_PHY_ID2                 0x1560U
#define CFG_ETH_PHY_ID2_MASK            0xFFF0U     /* ignore silicon revision */
/* ETH_nRST_MCU drives a BSS138 pulling STM6719 VCC2 low -> high level resets the PHY */
#define CFG_ETH_RST_PORT                HAL_GPIOB
#define CFG_ETH_RST_PIN                 HAL_GPIO_PIN_0
#define CFG_ETH_RST_ACTIVE_LEVEL        1
#define CFG_ETH_RST_PULSE_MS            10U
#define CFG_ETH_RST_RECOVERY_MS         350U        /* standard STM6719 tREC max 280 ms + PHY margin */
#define CFG_ETH_MDC_PORT                HAL_GPIOC
#define CFG_ETH_MDC_PIN                 HAL_GPIO_PIN_1
#define CFG_ETH_MDIO_PORT               HAL_GPIOA
#define CFG_ETH_MDIO_PIN                HAL_GPIO_PIN_2

/* ============================================================================
 * 11. CAN transceiver TCAN1044AVDRBRQ1 on FDCAN1 (PB8 RX / PB9 TX, AF9)
 *     STB strapped low (normal mode), VCC = +5V.
 * ==========================================================================*/
#define CFG_CAN_RX_PORT                 HAL_GPIOB
#define CFG_CAN_RX_PIN                  HAL_GPIO_PIN_8
#define CFG_CAN_TX_PORT                 HAL_GPIOB
#define CFG_CAN_TX_PIN                  HAL_GPIO_PIN_9
#define CFG_CAN_AF                      HAL_GPIO_AF_9
#define CFG_CAN_BITRATE_BPS             500000UL
#define CFG_CAN_SAMPLE_POINT_PCT        80U
#define CFG_CAN_TEST_STD_ID             0x7A5U
#define CFG_CAN_IDLE_SAMPLES            64U         /* RXD samples that must read recessive */
#define CFG_CAN_TX_TIMEOUT_MS           50U

/* ============================================================================
 * 12. Analog inputs, STM32 ADC3, VREF+ wired to +3V3
 * ==========================================================================*/
#define CFG_TEST_ANALOG_ENABLE          1
#define CFG_TEST_PDB_MUX_ENABLE         1
#define CFG_TEST_USB_POWER_ENABLE       1
#define CFG_TEST_CONTROL_ENABLE         1
#define CFG_TEST_USB_CDC_ENABLE         1
#define CFG_ADC_PORT                    HAL_GPIOE
#define CFG_ADC_VREF_MV                 3400U /* user measured TP1305 on 2026-12-06 */
#define CFG_ADC_USE_FACTORY_VREFINT      0U /* factory code 1661 contradicts measured rail; diagnostic only */
#define CFG_ADC_VREFINT_CAL_ADDRESS     0x08FFF810UL /* STM32C5 factory 12-bit calibration, low halfword */
#define CFG_ADC_VREFINT_CAL_MV          3300U
#define CFG_ADC_SAMPLES                 16U
#define CFG_ADC_TIMEOUT_MS              20U
#define CFG_ADC_CLOCK_PRESCALER          HAL_RCC_ADCDAC_PRESCALER16 /* 9MHz; datasheet valid range 8..36MHz */
#define CFG_ADC_VREF_IN_PIN              HAL_GPIO_PIN_8  /* +1V25_REF, TP1308/1315 */
#define CFG_ADC_VREF_IN_CHANNEL          HAL_ADC_CHANNEL_4
#define CFG_ADC_CURR_IN_PIN              HAL_GPIO_PIN_9  /* TP1314 */
#define CFG_ADC_CURR_IN_CHANNEL          HAL_ADC_CHANNEL_5
#define CFG_ADC_VBUS_MGMT_PIN            HAL_GPIO_PIN_13 /* TP502, R47=3k3/R48=5k1 */
#define CFG_ADC_VBUS_MGMT_CHANNEL        HAL_ADC_CHANNEL_9
#define CFG_ADC_PDB_PIN                  HAL_GPIO_PIN_14 /* TP723 */
#define CFG_ADC_PDB_CHANNEL              HAL_ADC_CHANNEL_10
#define CFG_ADC_CURR_CAN_PIN             HAL_GPIO_PIN_15 /* TP609 */
#define CFG_ADC_CURR_CAN_CHANNEL         HAL_ADC_CHANNEL_11
#define CFG_ADC_REF_EXPECTED_MV          1250U
/* User cross-check: TP1308=1248mV, TP502=3002mV at TP1305=3400mV. */
#define CFG_ADC_REF_TOLERANCE_MV         100U
#define CFG_ADC_MGMT_EXPECTED_MV         3036U /* 5V * 5.1/(3.3+5.1) */
#define CFG_ADC_MGMT_TOLERANCE_MV        200U
#define CFG_CURRENT_SENSE_GAIN          25U  /* INA190A1 */
#define CFG_INPUT_SHUNT_UOHM            1000U /* R196 || R197: 2mOhm || 2mOhm */
#define CFG_CAN_SHUNT_UOHM              10000U /* R226: 10mOhm */

/* CD74HC4067QRGYRQ1 (IC12), controlled by MCP23017 port A.
 * S0=GPA7, S1=GPA6, S2=GPA5, S3=GPA4, /EN=GPA3. Preserve GPA0..2.
 * Port1..4 VBUS -> I7,I6,I5,I4; Rtop=100k/Rbottom=10k. I12=24V monitor.
 * I0..3 are expansion ports 8..5; I8..11 and I13..15 are unconnected. */
#define CFG_PDB_MUX_CONTROL_MASK         0xF8U
#define CFG_PDB_MUX_DISABLE_MASK         0x08U
#define CFG_PDB_MUX_PORT_CHANNELS        { 7U, 6U, 5U, 4U }
#define CFG_PDB_MUX_VIN_CHANNEL          12U
#define CFG_PDB_MUX_DIVIDER              11U
#define CFG_PDB_MUX_SETTLE_MS            30U
#define CFG_MCP_REG_IODIRA               0x00U
#define CFG_MCP_REG_IODIRB               0x01U
#define CFG_MCP_REG_GPIOA                0x12U
#define CFG_MCP_REG_GPIOB                0x13U
#define CFG_MCP_REG_OLATA                0x14U
#define CFG_MCP_REG_OLATB                0x15U

/* ============================================================================
 * 13. CAN supply, termination and indicator control
 * ==========================================================================*/
#define CFG_CAN_POWER_PORT              HAL_GPIOD
#define CFG_CAN_POWER_PIN               HAL_GPIO_PIN_13 /* V_CAN_ENABLE, TP607 */
#define CFG_CAN_POWER_ACTIVE_LEVEL      1U /* T12 pulls T11 P-FET gates down */
#define CFG_CAN_POWER_SETTLE_MS          100U
#define CFG_CAN_IDLE_OFFSET_TOL_MV       100U
#define CFG_CAN_TERM_PORT               HAL_GPIOE
#define CFG_CAN_TERM_PIN                HAL_GPIO_PIN_5 /* TP605; external 10k pull-up */
#define CFG_CAN_TERM_ACTIVE_LEVEL       1U
#define CFG_CAN_LINK_PORT               HAL_GPIOD
#define CFG_CAN_LINK_PIN                HAL_GPIO_PIN_14
/* User confirms this signal is NOT CONNECTED. Excluded from all tests. */
#define CFG_CAN_LINK_PHYSICALLY_CONNECTED 0U
#define CFG_PHY_LINK_LED_PORT           HAL_GPIOB
#define CFG_PHY_LINK_LED_PIN            HAL_GPIO_PIN_1 /* T3 gate, TP406 */
#define CFG_PHY_LINK_LED_ACTIVE_LEVEL   1U
#define CFG_PGOOD_PORT                  HAL_GPIOE
#define CFG_PGOOD_PIN                   HAL_GPIO_PIN_3 /* TP1311 */
#define CFG_PGOOD_ACTIVE_LEVEL          1U

/* ============================================================================
 * 14. USB-A power switches and PAC1720 measurement
 * ==========================================================================*/
#define CFG_USB_POWER_PORT              HAL_GPIOD
#define CFG_USB_A1_ENABLE_PIN           HAL_GPIO_PIN_0 /* IC20 AP22653, TP1201 */
#define CFG_USB_A2_ENABLE_PIN           HAL_GPIO_PIN_1 /* IC21 AP22653 */
#define CFG_USB_A_ENABLE_ACTIVE_LEVEL   1U
#define CFG_USB_A1_FAULT_PIN            HAL_GPIO_PIN_6 /* active low, TP1203 */
#define CFG_USB_A2_FAULT_PIN            HAL_GPIO_PIN_7 /* active low */
#define CFG_PAC_ALERT_PIN               HAL_GPIO_PIN_5 /* active low, TP1209 */
#define CFG_PAC_SHUNT_UOHM              20000U /* R183/R184 four-terminal 20mOhm */
#define CFG_PAC_SENSE_SERIES_OHM        100U /* R179..182; SENSE+ bias causes approx -0.5A offset */
#define CFG_PAC_REG_CONFIG              0x00U
#define CFG_PAC_REG_RATE                0x01U
#define CFG_PAC_REG_VSOURCE_CONFIG      0x0AU
#define CFG_PAC_REG_VSENSE1_CONFIG      0x0BU
#define CFG_PAC_REG_VSENSE2_CONFIG      0x0CU
#define CFG_PAC_REG_VSENSE1             0x0DU /* high then low */
#define CFG_PAC_REG_VSENSE2             0x0FU
#define CFG_PAC_REG_VSOURCE1            0x11U
#define CFG_PAC_REG_VSOURCE2            0x13U
#define CFG_USB_A_SETTLE_MS             1000U
#define CFG_USB_A_MIN_MV                4500U
#define CFG_USB_A_OFF_MAX_MV            500U
#define CFG_USB_A_MAX_MV                5500U

/* ============================================================================
 * 15. Heartbeat: TIM2 CH4 on PA8 AF14, active-high T1 gate, TP306
 * ==========================================================================*/
#define CFG_HEARTBEAT_PORT              HAL_GPIOA
#define CFG_HEARTBEAT_PIN               HAL_GPIO_PIN_8
#define CFG_HEARTBEAT_AF                HAL_GPIO_AF_14
#define CFG_HEARTBEAT_PWM_HZ            1000U
#define CFG_HEARTBEAT_PWM_STEPS         1000U
#define CFG_HEARTBEAT_FADE_HALF_MS       1500U

/* Ethernet diagnostic peer supplied by user. No static local address claimed. */
#define CFG_ETH_GATEWAY_IPV4            { 192U, 168U, 0U, 1U }
#define CFG_ETH_LINK_TIMEOUT_MS         6000U
#define CFG_ETH_ARP_TIMEOUT_MS          10000U
#define CFG_ETH_REQUIRE_GATEWAY         1U /* user connected gateway 192.168.0.1 */

/* Explicit SWD one-shot only: Port1 default-VBUS converter diagnostic.
 * HS_G / T6 is the optional boost bypass, NOT the 24V -> 5V enable.
 * TP810 is SW1, not the output (TP803). CLK_ON wakes register writes.
 * MPQ4242GVE-0001 has OTP-enabled VIN OVP: 21.4..23.4V rising (typ22.4V),
 * 2V hysteresis. It shuts down at the board's measured 24.01V input.
 * Datasheet pp8/24 explicitly distinguishes -0001 from -0000 (OVP disabled).
 * This is not a public volatile I2C setting; do not attempt an OTP rewrite.
 * A diagnostic at 18V is needed to verify operation below OVP. */
#define CFG_PD_REG_PWR_CTL2             0x19U
#define CFG_PD_REG_CLK_ON               0x39U /* write-only; wake before register writes without a sink */
#define CFG_PD_FORCE_VBUS_MASK          0x80U
#define CFG_PD_POWER_TEST_SAMPLES       10U
#define CFG_PD_POWER_TEST_INTERVAL_MS   200U
#define CFG_PD_POWER_TEST_MAX_MV        5600U

#endif /* CONFIG_H */
