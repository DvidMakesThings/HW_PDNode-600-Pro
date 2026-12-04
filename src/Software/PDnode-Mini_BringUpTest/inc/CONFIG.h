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
#define CFG_REPORT_BUFFER_SIZE          16384U      /* includes all mux channels and PHY diagnostics */
#define CFG_REPORT_EXTRA_BUFFER_SIZE    8192U       /* maximum diagnostics for one test */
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
#define CFG_TCA9548A_SCAN_ALL_CHANNELS  1
#define CFG_RESET_PULSE_MS              2U
#define CFG_RESET_RECOVERY_MS           5U

/* ============================================================================
 * 8. USB-PD controller behind TCA9548A channel 0 (IC16: MPQ4242 or SC87580Q)
 *    Powered from +24V VIN; EN = 24V divider (enabled while MCP23017 GPB0 is hi-Z).
 * ==========================================================================*/
#define CFG_PD_TCA_CHANNEL              0U
#define CFG_PD_I2C_ADDR                 0x61U       /* default for both parts */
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
#define CFG_ETH_MDIO_HALF_PERIOD_US     5U          /* GPIO diagnostic: at most 100 kHz MDC */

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

#endif /* CONFIG_H */
