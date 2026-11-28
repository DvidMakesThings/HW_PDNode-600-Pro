/**
 * @file tasks/PDCardTask.h
 * @brief USB-C PDCard monitoring and control task (8 ports).
 *
 * Each slot hosts a PDCard-4242 with:
 *   - MPQ4242GVE USB-PD 3.0 source controller, accessed via TCA9548A
 *     I2C mux (channel 0-7 maps to port 0-7)
 *   - MCP23017 GPIO expanders (0x20-0x23, 2 ports each):
 *       outputs: PMIC_EN (active-LOW), PD_ENABLE (active-HIGH)
 *       inputs:  PD_IRQ, PDC_DET, PD_ATTACH, PGOOD_COMBINED, PD_RESET
 *   - VBUS voltage via CD74HC4067 analog mux (channels 8-15)
 *   - Output current via INA219BIDCNT (same I2C bus as MPQ4242 via TCA9548A)
 *
 * NOTE: PCB v1.0.0 hardware defect — SDA/SCL traces are swapped on
 * MCP23017s 0x20-0x23. Set ENABLE_MCP23017_PORT_0123=0 to disable
 * GPIO control until the hardware is corrected.
 *
 * @project PDNode-600 Pro
 */

#pragma once
#include "../CONFIG.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PDCARD_NUM_PORTS 8

/** Live telemetry snapshot for one PDCard port. */
typedef struct {
    bool     card_present;   /**< PDCard module inserted (PDC_DET via MCP23017)  */
    bool     enabled;        /**< PMIC_EN asserted — converter and PDC powered    */
    bool     attached;       /**< USB-C sink device attached (VBUS > 1 V)         */
    bool     pd_active;      /**< PD contract established                         */
    bool     fault;          /**< Fault event seen in last poll window             */
    bool     pgood;          /**< PGOOD_COMBINED signal from PDCard                */
    float    vbus_v;         /**< VBUS voltage in V (analog mux ADC)              */
    float    current_a;      /**< Output current in A (INA219 via TCA9548A)       */
    float    contract_w;     /**< PD contracted power in Watts                    */
    uint8_t  pdo_index;      /**< Selected PDO 1-7; 0 = no contract               */
    bool     pdo_is_pps;     /**< true = APDO/PPS, false = fixed PDO              */
    uint32_t uptime_s;       /**< Seconds since last USB-C attach event           */
    char     contract[32];   /**< e.g. "20.0V 2.25A (45W)" or "No Contract"      */
} pdcard_telemetry_t;

/** Create and start the PDCard monitoring task. */
BaseType_t PDCardTask_Init(bool enable);

/** Returns true once the task has completed initialisation. */
bool PDCard_IsReady(void);

/**
 * @brief Get a telemetry snapshot for one port.
 * @param port  Port index 0-7
 * @param out   Destination struct
 * @return true on success
 */
bool PDCard_GetTelemetry(uint8_t port, pdcard_telemetry_t *out);

/**
 * @brief Request enable or disable of a PDCard port.
 *
 * Drives PD_ENABLE and PMIC_EN via MCP23017 (if available) and the
 * MPQ4242 EN bit via TCA9548A. Processed on the next task poll cycle.
 *
 * @param port  Port index 0-7
 * @param on    true = enable, false = disable
 * @return true if request was accepted
 */
bool PDCard_SetEnable(uint8_t port, bool on);

#ifdef __cplusplus
}
#endif
