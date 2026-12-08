/**
 * @file    param_table.c
 * @brief   The parameter table of the PDNode-Mini and its binding to the
 *          device services.
 *
 * To add a parameter: add a row to g_param_table (keep it sorted by
 * identifier) and a case to the read and, when writable, write function of
 * its group. No interface code needs to be changed.
 *
 * Measured and negotiated values of the USB-PD ports have separate
 * parameters: "pd.measured_*" is a measurement on the board, "pd.contract_*"
 * is what the controller reports about the PD contract. A value that could
 * not be read is reported as ::PARAM_ERR_UNAVAILABLE, never as a number.
 */

#include "param_table.h"

#include <stdio.h>
#include <string.h>

#include "bsp_can.h"
#include "bsp_flash.h"
#include "auth.h"
#include "bsp_i2c.h"
#include "bsp_smbus.h"
#include "bsp_system.h"
#include "calibration.h"
#include "can_bus.h"
#include "fw_update.h"
#include "health.h"
#include "identity.h"
#include "measurement_log.h"
#include "mpq4242.h"
#include "net.h"
#include "pac1720.h"
#include "pd_ports.h"
#include "power_mon.h"
#include "settings.h"
#include "usb_role.h"
#include "usba_ports.h"
#include "FreeRTOS.h"

/* Short forms for the table. */
#define R     PARAM_FLAG_READ
#define RW    PARAM_FLAG_RW
#define ACT   (PARAM_FLAG_WRITE | PARAM_FLAG_ACTION)
#define SEC   (PARAM_FLAG_RW | PARAM_FLAG_SECRET)
#define T_B   PARAM_TYPE_BOOL
#define T_U   PARAM_TYPE_U32
#define T_I   PARAM_TYPE_I32
#define T_S   PARAM_TYPE_STRING
#define T_IP  PARAM_TYPE_IP4
#define PD_N  ((uint8_t)CFG_PD_PORT_COUNT)
#define UA_N  ((uint8_t)CFG_USBA_PORT_COUNT)
#define SL_N  ((uint8_t)CFG_FWSTORE_SLOT_COUNT)
#define CAL_N ((uint8_t)CAL_CHANNEL_COUNT)
#define HF_N  ((uint8_t)HEALTH_FLAG_COUNT)
#define TK_N  ((uint8_t)HEALTH_STACKS_MAX)
#define NS    PARAM_FLAG_NOSNMP
#define NAME_MAX ((int32_t)SETTINGS_NAME_MAX - 1)
/** Largest voltage of a power data object. */
#define PDO_V_MAX ((int32_t)MPQ4242_VOLTAGE_MAX_MV)
/** Largest current of a power data object. */
#define PDO_I_MAX ((int32_t)MPQ4242_CURRENT_MAX_MA)
/** Largest power of a power data object. */
#define PDO_P_MAX ((int32_t)MPQ4242_POWER_MAX_MW)
/** Largest current limit of the USB-A monitor: full scale of the widest
 *  sense range (80 mV) plus the rounding of the end value. */
#define UA_I_MAX  ((int32_t)((80000ULL * 1000ULL) / CFG_PAC_SHUNT_UOHM) + 2)

/** First item of the fields of PDO2; four items per object. */
#define PD_ITEM_PDO2        44U
/** Item number of the first protection setting; the others follow in the
 *  order of mpq4242_protection_t. */
#define PD_ITEM_PROT        100U
/** Last item of the fields of PDO7. */
#define PD_ITEM_PDO7_LAST   67U
/** Item of the read-back of PDO1; one item per object. */
#define PD_ITEM_ADVERTISED1 71U

/** Item of a field (0 type, 1 voltage, 2 minimum voltage, 3 current) of the
 *  power data object k (2..7). */
#define PDO_ITEM(k, field)  (PD_ITEM_PDO2 + (((k) - 2U) * 4U) + (field))

/** Table rows of the four fields of one power data object (2..7). */
#define PDO_ROWS(k) \
  { PARAM_ID(PG_PD, PDO_ITEM(k, 0U)), "pd.pdo" #k "_type",        "",   T_U, RW, PD_N, 0, 2 }, \
  { PARAM_ID(PG_PD, PDO_ITEM(k, 1U)), "pd.pdo" #k "_voltage",     "mV", T_U, RW, PD_N, 0, PDO_V_MAX }, \
  { PARAM_ID(PG_PD, PDO_ITEM(k, 2U)), "pd.pdo" #k "_min_voltage", "mV", T_U, RW, PD_N, 0, PDO_V_MAX }, \
  { PARAM_ID(PG_PD, PDO_ITEM(k, 3U)), "pd.pdo" #k "_current",     "mA", T_U, RW, PD_N, 0, PDO_I_MAX }

/** Number of library profiles. */
#define LIB_N ((uint8_t)CFG_PD_LIBRARY_COUNT)
/** Item of pd.profile_source. */
#define PD_ITEM_SOURCE      43U
/** Items that the library profiles share with the stored profile of a port:
 *  largest power (35U in the table) and current of PDO1 (40U). */
#define PDO_ITEM_MAX_POWER  35U
#define PDO_ITEM_PDO1_CURRENT 40U

/** Table rows of the four fields of one power data object (2..7) of a
 *  library profile; same item numbers as for a port. */
#define LIB_PDO_ROWS(k) \
  { PARAM_ID(PG_PDLIB, PDO_ITEM(k, 0U)), "pdlib.pdo" #k "_type",        "",   T_U, RW, LIB_N, 0, 2 }, \
  { PARAM_ID(PG_PDLIB, PDO_ITEM(k, 1U)), "pdlib.pdo" #k "_voltage",     "mV", T_U, RW, LIB_N, 0, PDO_V_MAX }, \
  { PARAM_ID(PG_PDLIB, PDO_ITEM(k, 2U)), "pdlib.pdo" #k "_min_voltage", "mV", T_U, RW, LIB_N, 0, PDO_V_MAX }, \
  { PARAM_ID(PG_PDLIB, PDO_ITEM(k, 3U)), "pdlib.pdo" #k "_current",     "mA", T_U, RW, LIB_N, 0, PDO_I_MAX }

const param_desc_t g_param_table[] = {
  /* id                          name                  unit   type  flags count min max */
  /* -- Group 1: system ------------------------------------------------------ */
  { PARAM_ID(PG_SYS, 1U),  "sys.name",            "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 2U),  "sys.vendor",          "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 3U),  "sys.hw_version",      "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 4U),  "sys.fw_version",      "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 5U),  "sys.label",           "",    T_S,  RW,  0U,   0, (int32_t)SETTINGS_LABEL_MAX - 1 },
  { PARAM_ID(PG_SYS, 6U),  "sys.uptime",          "s",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 7U),  "sys.health",          "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 8U),  "sys.reset_cause",     "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 9U),  "sys.serial",          "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 10U), "sys.unsaved",         "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 11U), "sys.save",            "",    T_B,  ACT, 0U,   0, 1 },
  { PARAM_ID(PG_SYS, 12U), "sys.reboot",          "",    T_B,  ACT, 0U,   0, 1 },
  { PARAM_ID(PG_SYS, 13U), "sys.factory_reset",   "",    T_B,  ACT, 0U,   0, 1 },
  { PARAM_ID(PG_SYS, 14U), "sys.heap_free",       "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 15U), "sys.heap_min_free",   "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 16U), "sys.restart_required", "",   T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 17U), "sys.health_history",  "",    T_U,  R,   0U,   0, 0 },
  /* Health flags: instance = bit number + 1. */
  { PARAM_ID(PG_SYS, 18U), "sys.fault_name",      "",    T_S,  R | NS, HF_N, 0, 0 },
  { PARAM_ID(PG_SYS, 19U), "sys.fault_count",     "",    T_U,  R,   HF_N, 0, 0 },
  { PARAM_ID(PG_SYS, 20U), "sys.fault_set_time",  "s",   T_U,  R,   HF_N, 0, 0 },
  { PARAM_ID(PG_SYS, 21U), "sys.fault_clear_time", "s",  T_U,  R,   HF_N, 0, 0 },
  /* Tasks: instance = position in the task list + 1. */
  { PARAM_ID(PG_SYS, 22U), "sys.task_count",      "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 23U), "sys.task_name",       "",    T_S,  R | NS, TK_N, 0, 0 },
  { PARAM_ID(PG_SYS, 24U), "sys.task_stack_free", "B",   T_U,  R | NS, TK_N, 0, 0 },
  { PARAM_ID(PG_SYS, 25U), "sys.task_supervised", "",    T_B,  R | NS, TK_N, 0, 0 },
  { PARAM_ID(PG_SYS, 26U), "sys.i2c_errors",      "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 27U), "sys.smbus_errors",    "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 28U), "sys.watchdog",        "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 29U), "sys.heap_size",       "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_SYS, 30U), "sys.fault_detail",    "",    T_S,  R | NS, HF_N, 0, 0 },
  { PARAM_ID(PG_SYS, 31U), "sys.clear_fault_history", "", T_B, ACT, 0U,   0, 1 },
  { PARAM_ID(PG_SYS, 32U), "sys.clear_meas_history", "", T_B,  ACT, 0U,   0, 1 },
  { PARAM_ID(PG_SYS, 33U), "sys.meas_clearing",   "",    T_B,  R,   0U,   0, 0 },
  /* -- Group 2: supply input ------------------------------------------------ */
  { PARAM_ID(PG_IN, 1U),   "in.voltage",          "mV",  T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_IN, 2U),   "in.current",          "mA",  T_I,  R,   0U,   0, 0 },
  { PARAM_ID(PG_IN, 3U),   "in.power",            "mW",  T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_IN, 4U),   "in.pgood",            "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_IN, 5U),   "in.reference",        "mV",  T_U,  R,   0U,   0, 0 },
  /* -- Group 3: USB-PD ports ------------------------------------------------ */
  { PARAM_ID(PG_PD, 1U),   "pd.count",            "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_PD, 2U),   "pd.enable",           "",    T_B,  RW,  PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 3U),   "pd.present",          "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 4U),   "pd.attached",         "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 5U),   "pd.measured_voltage", "mV",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 6U),   "pd.contract_power",   "mW",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 7U),   "pd.pdo",              "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 8U),   "pd.pps",              "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 9U),   "pd.fault",            "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 10U),  "pd.fault_events",     "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 11U),  "pd.sink_max_current", "mA",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 12U),  "pd.vout_register",    "mV",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 13U),  "pd.comm_ok",          "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 14U),  "pd.current_limit",    "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 15U),  "pd.name",             "",    T_S,  RW,  PD_N, 0, NAME_MAX },
  { PARAM_ID(PG_PD, 16U),  "pd.state",            "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 17U),  "pd.startup",          "",    T_U,  RW,  PD_N, 0, 2 },
  { PARAM_ID(PG_PD, 18U),  "pd.contract_voltage", "mV",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 19U),  "pd.contract_current", "mA",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 20U),  "pd.cable_5a",         "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 21U),  "pd.mismatch",         "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 22U),  "pd.plug_flipped",     "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 23U),  "pd.temp_warning",     "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 24U),  "pd.status_raw",       "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 25U),  "pd.controller",       "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 26U),  "pd.age",              "ms",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 27U),  "pd.profile_mode",     "",    T_U,  RW,  PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 28U),  "pd.profile_state",    "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 29U),  "pd.profile_apply",    "",    T_B,  ACT, PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 30U),  "pd.profile_copy",     "",    T_B,  ACT, PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 31U),  "pd.restart",          "",    T_B,  ACT, PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 32U),  "pd.profile_writes",   "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 33U),  "pd.measured_age",     "ms",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 34U),  "pd.advertised_max_power", "mW", T_U, R, PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 35U),  "pd.profile_max_power", "mW", T_U,  R,   PD_N, 0, PDO_P_MAX },
  { PARAM_ID(PG_PD, 36U),  "pd.profile_modified", "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 37U),  "pd.measured_current", "mA",  T_I,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 38U),  "pd.measured_power",   "mW",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 39U),  "pd.short_to_supply",  "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 40U),  "pd.pdo1_current",     "mA",  T_U,  RW,  PD_N, (int32_t)MPQ4242_FIXED_CURRENT_STEP_MA, PDO_I_MAX },
  { PARAM_ID(PG_PD, 41U),  "pd.ntc_event",        "",    T_B,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 42U),  "pd.input_low",        "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 43U),  "pd.profile_source",   "",    T_U,  RW,  PD_N, 0, (int32_t)CFG_PD_LIBRARY_COUNT },
  PDO_ROWS(2),
  PDO_ROWS(3),
  PDO_ROWS(4),
  PDO_ROWS(5),
  PDO_ROWS(6),
  PDO_ROWS(7),
  { PARAM_ID(PG_PD, 71U),  "pd.advertised1",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 72U),  "pd.advertised2",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 73U),  "pd.advertised3",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 74U),  "pd.advertised4",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 75U),  "pd.advertised5",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 76U),  "pd.advertised6",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 77U),  "pd.advertised7",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 80U),  "pd.fault_recovery",   "",    T_U,  RW,  PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 81U),  "pd.fault_retry_limit", "",   T_U,  RW,  PD_N, 0, 255 },
  { PARAM_ID(PG_PD, 82U),  "pd.fault_retry_delay", "s",  T_U,  RW,  PD_N, 1, (int32_t)CFG_FAULT_RETRY_DELAY_MAX_S },
  { PARAM_ID(PG_PD, 83U),  "pd.fault_state",      "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 84U),  "pd.fault_retries",    "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 85U),  "pd.fault_clear",      "",    T_B,  ACT, PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 86U),  "pd.fault_registers",  "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 87U),  "pd.fault_phase",      "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 88U),  "pd.fault_vbus",       "mV",  T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 89U),  "pd.fault_time",       "s",   T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 90U),  "pd.prot_mode",        "",    T_U,  RW,  PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 91U),  "pd.prot_state",       "",    T_U,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 92U),  "pd.prot_copy",        "",    T_B,  ACT, PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 93U),  "pd.fault_setpoint",   "",    T_S,  R,   PD_N, 0, 0 },
  { PARAM_ID(PG_PD, 94U),  "pd.hard_reset",       "",    T_B,  ACT, PD_N, 0, 1 },
  { PARAM_ID(PG_PD, 95U),  "pd.current_source",   "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_PD, 100U), "pd.prot_otp_threshold", "", T_U, RW, PD_N, 0, 3 },
  { PARAM_ID(PG_PD, 101U), "pd.prot_otw1_threshold", "", T_U, RW, PD_N, 0, 7 },
  { PARAM_ID(PG_PD, 102U), "pd.prot_otw2_threshold", "", T_U, RW, PD_N, 0, 7 },
  { PARAM_ID(PG_PD, 103U), "pd.prot_cc_blank_time", "", T_U, RW, PD_N, 0, 3 },
  { PARAM_ID(PG_PD, 104U), "pd.prot_peak_limit", "", T_U, RW, PD_N, 0, 3 },
  { PARAM_ID(PG_PD, 105U), "pd.prot_vin_low1_threshold", "", T_U, RW, PD_N, 0, 15 },
  { PARAM_ID(PG_PD, 106U), "pd.prot_vin_low2_threshold", "", T_U, RW, PD_N, 0, 15 },
  { PARAM_ID(PG_PD, 107U), "pd.prot_vin_low3_threshold", "", T_U, RW, PD_N, 0, 15 },
  { PARAM_ID(PG_PD, 108U), "pd.prot_vin_low_blank_time", "", T_U, RW, PD_N, 0, 3 },
  { PARAM_ID(PG_PD, 109U), "pd.prot_vin_low1_power", "", T_U, RW, PD_N, 1, 255 },
  { PARAM_ID(PG_PD, 110U), "pd.prot_vin_low2_power", "", T_U, RW, PD_N, 1, 255 },
  { PARAM_ID(PG_PD, 111U), "pd.prot_otw1_power", "", T_U, RW, PD_N, 1, 255 },
  { PARAM_ID(PG_PD, 112U), "pd.prot_otw2_power", "", T_U, RW, PD_N, 1, 255 },
  /* -- Group 4: rear USB-A ports (all electrical values are measured) -------- */
  { PARAM_ID(PG_USBA, 1U), "usba.count",          "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USBA, 2U), "usba.enable",         "",    T_B,  RW,  UA_N, 0, 1 },
  { PARAM_ID(PG_USBA, 3U), "usba.fault",          "",    T_B,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 4U), "usba.voltage",        "mV",  T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 5U), "usba.current",        "mA",  T_I,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 6U), "usba.power",          "mW",  T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 7U), "usba.name",           "",    T_S,  RW,  UA_N, 0, NAME_MAX },
  { PARAM_ID(PG_USBA, 8U), "usba.state",          "",    T_B,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 9U), "usba.startup",        "",    T_U,  RW,  UA_N, 0, 2 },
  { PARAM_ID(PG_USBA, 10U), "usba.limit_status",  "",    T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 11U), "usba.limit_events",  "",    T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 12U), "usba.fault_events",  "",    T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 13U), "usba.full_scale",    "mA",  T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 14U), "usba.age",           "ms",  T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 15U), "usba.alert",         "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USBA, 16U), "usba.monitor_ok",    "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USBA, 17U), "usba.config_applied", "",   T_B,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 18U), "usba.fault_state",   "",    T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 19U), "usba.fault_retries", "",    T_U,  R,   UA_N, 0, 0 },
  { PARAM_ID(PG_USBA, 20U), "usba.voltage_high",  "mV",  T_U,  RW,  UA_N, 0, (int32_t)PAC1720_VSOURCE_FULL_SCALE_MV },
  { PARAM_ID(PG_USBA, 21U), "usba.voltage_low",   "mV",  T_U,  RW,  UA_N, 0, (int32_t)PAC1720_VSOURCE_FULL_SCALE_MV },
  { PARAM_ID(PG_USBA, 22U), "usba.current_high",  "mA",  T_I,  RW,  UA_N, -UA_I_MAX, UA_I_MAX },
  { PARAM_ID(PG_USBA, 23U), "usba.current_low",   "mA",  T_I,  RW,  UA_N, -UA_I_MAX, UA_I_MAX },
  { PARAM_ID(PG_USBA, 24U), "usba.alert_enable",  "",    T_U,  RW,  UA_N, 0, 3 },
  { PARAM_ID(PG_USBA, 25U), "usba.current_sample_time", "", T_U, RW, UA_N, 0, (int32_t)PAC1720_CURRENT_SAMPLE_TIME_MAX },
  { PARAM_ID(PG_USBA, 26U), "usba.current_averaging", "", T_U, RW,  UA_N, 0, (int32_t)PAC1720_AVERAGING_MAX },
  { PARAM_ID(PG_USBA, 27U), "usba.current_range", "",    T_U,  RW,  UA_N, 0, (int32_t)PAC1720_CURRENT_RANGE_MAX },
  { PARAM_ID(PG_USBA, 28U), "usba.voltage_sample_time", "", T_U, RW, UA_N, 0, (int32_t)PAC1720_VOLTAGE_SAMPLE_TIME_MAX },
  { PARAM_ID(PG_USBA, 29U), "usba.voltage_averaging", "", T_U, RW,  UA_N, 0, (int32_t)PAC1720_AVERAGING_MAX },
  { PARAM_ID(PG_USBA, 30U), "usba.fault_recovery", "",   T_U,  RW,  UA_N, 0, 1 },
  { PARAM_ID(PG_USBA, 31U), "usba.fault_retry_limit", "", T_U, RW,  UA_N, 0, 255 },
  { PARAM_ID(PG_USBA, 32U), "usba.fault_retry_delay", "s", T_U, RW, UA_N, 1, (int32_t)CFG_FAULT_RETRY_DELAY_MAX_S },
  { PARAM_ID(PG_USBA, 33U), "usba.fault_clear",   "",    T_B,  ACT, UA_N, 0, 1 },
  /* -- Group 5: management and front USB ------------------------------------ */
  { PARAM_ID(PG_USB, 1U),  "usb.role",            "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 2U),  "usb.mgmt_attached",   "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 3U),  "usb.mgmt_vbus",       "mV",  T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 4U),  "usb.console",         "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 5U),  "usb.stick",           "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 6U),  "usb.front_fault",     "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 7U),  "usb.pool_free",       "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 8U),  "usb.pool_min_free",   "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_USB, 9U),  "usb.pool_size",       "B",   T_U,  R,   0U,   0, 0 },
  /* -- Group 6: CAN ---------------------------------------------------------- */
  { PARAM_ID(PG_CAN, 1U),  "can.node_id",         "",    T_U,  RW,  0U,   1, 127 },
  { PARAM_ID(PG_CAN, 2U),  "can.supply",          "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_CAN, 3U),  "can.termination",     "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_CAN, 4U),  "can.tx_fd",           "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_CAN, 5U),  "can.status_period",   "ms",  T_U,  RW,  0U,   0, 60000 },
  { PARAM_ID(PG_CAN, 6U),  "can.current",         "mA",  T_I,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 7U),  "can.bus_off",         "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 8U),  "can.tx_errors",       "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 9U),  "can.rx_errors",       "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 10U), "can.rx_frames",       "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 11U), "can.tx_frames",       "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 12U), "can.peer",            "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 13U), "can.power",           "mW",  T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 14U), "can.nominal_bitrate", "bit/s", T_U, RW, 0U,   0, (int32_t)CFG_CAN_NOMINAL_BITRATE_MAX },
  { PARAM_ID(PG_CAN, 15U), "can.data_bitrate",    "bit/s", T_U, RW, 0U,   0, (int32_t)CFG_CAN_DATA_BITRATE_MAX },
  { PARAM_ID(PG_CAN, 16U), "can.active_nominal_bitrate", "bit/s", T_U, R, 0U, 0, 0 },
  { PARAM_ID(PG_CAN, 17U), "can.active_data_bitrate", "bit/s", T_U, R, 0U, 0, 0 },
  { PARAM_ID(PG_CAN, 18U), "can.supply_state",    "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 19U), "can.termination_state", "",  T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 20U), "can.recoveries",      "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 21U), "can.rx_dropped",      "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 22U), "can.error_passive",   "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 23U), "can.error_warning",   "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_CAN, 24U), "can.tx_brs",          "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_CAN, 25U), "can.nominal_sample_point", "permille", T_U, R, 0U, 0, 0 },
  { PARAM_ID(PG_CAN, 26U), "can.data_sample_point", "permille", T_U, R, 0U, 0, 0 },
  { PARAM_ID(PG_CAN, 27U), "can.bitrate_fallback", "",   T_B,  R,   0U,   0, 0 },
  /* -- Group 7: network ------------------------------------------------------ */
  { PARAM_ID(PG_NET, 1U),  "net.dhcp",            "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_NET, 2U),  "net.ip",              "",    T_IP, RW,  0U,   0, 0 },
  { PARAM_ID(PG_NET, 3U),  "net.mask",            "",    T_IP, RW,  0U,   0, 0 },
  { PARAM_ID(PG_NET, 4U),  "net.gateway",         "",    T_IP, RW,  0U,   0, 0 },
  { PARAM_ID(PG_NET, 5U),  "net.dns",             "",    T_IP, RW,  0U,   0, 0 },
  { PARAM_ID(PG_NET, 6U),  "net.hostname",        "",    T_S,  RW,  0U,   1, (int32_t)SETTINGS_HOSTNAME_MAX - 1 },
  { PARAM_ID(PG_NET, 7U),  "net.mac",             "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 8U),  "net.link",            "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 9U),  "net.speed",           "Mbit/s", T_U, R, 0U,   0, 0 },
  { PARAM_ID(PG_NET, 10U), "net.active_ip",       "",    T_IP, R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 11U), "net.active_mask",     "",    T_IP, R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 12U), "net.active_gateway",  "",    T_IP, R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 13U), "net.mdns",            "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_NET, 14U), "net.full_duplex",     "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 15U), "net.metrics",         "",    T_B,  RW,  0U,   0, 1 },
  { PARAM_ID(PG_NET, 16U), "net.heap_size",       "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 17U), "net.heap_used",       "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 18U), "net.heap_max_used",   "B",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 19U), "net.heap_errors",     "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 20U), "net.pbuf_count",      "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 21U), "net.pbuf_used",       "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 22U), "net.pbuf_max_used",   "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_NET, 23U), "net.pbuf_errors",     "",    T_U,  R,   0U,   0, 0 },
  /* -- Group 8: SNMP --------------------------------------------------------- */
  { PARAM_ID(PG_SNMP, 1U), "snmp.community_ro",   "",    T_S,  SEC, 0U,   1, (int32_t)SETTINGS_COMMUNITY_MAX - 1 },
  { PARAM_ID(PG_SNMP, 2U), "snmp.community_rw",   "",    T_S,  SEC, 0U,   1, (int32_t)SETTINGS_COMMUNITY_MAX - 1 },
  { PARAM_ID(PG_SNMP, 3U), "snmp.enable",         "",    T_B,  RW,  0U,   0, 1 },
  /* -- Group 9: firmware update --------------------------------------------- */
  { PARAM_ID(PG_FW, 1U),   "fw.state",            "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_FW, 2U),   "fw.progress",         "%",   T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_FW, 3U),   "fw.result",           "",    T_U,  R,   0U,   0, 0 },
  { PARAM_ID(PG_FW, 4U),   "fw.result_text",      "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_FW, 5U),   "fw.boot_version",     "",    T_S,  R,   0U,   0, 0 },
  { PARAM_ID(PG_FW, 7U),   "fw.slot_version",     "",    T_S,  R,   SL_N, 0, 0 },
  { PARAM_ID(PG_FW, 8U),   "fw.install",          "",    T_U,  ACT, 0U,   1, (int32_t)CFG_FWSTORE_SLOT_COUNT },
  { PARAM_ID(PG_FW, 9U),   "fw.capture",          "",    T_U,  ACT, 0U,   1, (int32_t)CFG_FWSTORE_SLOT_COUNT },

  /* Calibration: instance = channel number, see calibration.h. Not in the
     SNMP MIB. */
  { PARAM_ID(PG_CAL, 1U),  "cal.channel",         "",    T_S,  R | NS,   CAL_N, 0, 0 },
  { PARAM_ID(PG_CAL, 2U),  "cal.raw",             "",    T_I,  R | NS,   CAL_N, 0, 0 },
  { PARAM_ID(PG_CAL, 3U),  "cal.value",           "",    T_I,  R | NS,   CAL_N, 0, 0 },
  { PARAM_ID(PG_CAL, 4U),  "cal.gain",            "ppm", T_I,  RW | NS,  CAL_N, CFG_CAL_GAIN_MIN_PPM, CFG_CAL_GAIN_MAX_PPM },
  { PARAM_ID(PG_CAL, 5U),  "cal.offset",          "",    T_I,  RW | NS,  CAL_N, -CFG_CAL_OFFSET_MAX, CFG_CAL_OFFSET_MAX },
  { PARAM_ID(PG_CAL, 6U),  "cal.factory_present", "",    T_B,  R | NS,   0U,   0, 0 },
  { PARAM_ID(PG_CAL, 7U),  "cal.restore_factory", "",    T_B,  ACT | NS, 0U,   0, 1 },

  /* Password protection: state only. It is changed on the web page and on
     the USB command line. */
  { PARAM_ID(PG_AUTH, 1U), "auth.enabled",        "",    T_B,  R,   0U,   0, 0 },
  { PARAM_ID(PG_AUTH, 2U), "auth.password_set",   "",    T_B,  R,   0U,   0, 0 },

  /* -- Group 12: USB-PD profile library ---------------------------------- */
  /* Instance = profile number. A port takes a profile with
     pd.profile_source; pdlib.apply copies a changed profile to the ports
     that use it and applies it there. */
  { PARAM_ID(PG_PDLIB, 1U),  "pdlib.count",       "",    T_U,  R,   0U,    0, 0 },
  { PARAM_ID(PG_PDLIB, 2U),  "pdlib.name",        "",    T_S,  RW,  LIB_N, 0, NAME_MAX },
  { PARAM_ID(PG_PDLIB, 3U),  "pdlib.apply",       "",    T_B,  ACT, LIB_N, 0, 1 },
  { PARAM_ID(PG_PDLIB, 35U), "pdlib.max_power",   "mW",  T_U,  R,   LIB_N, 0, PDO_P_MAX },
  { PARAM_ID(PG_PDLIB, 40U), "pdlib.pdo1_current", "mA", T_U,  RW,  LIB_N, (int32_t)MPQ4242_FIXED_CURRENT_STEP_MA, PDO_I_MAX },
  LIB_PDO_ROWS(2),
  LIB_PDO_ROWS(3),
  LIB_PDO_ROWS(4),
  LIB_PDO_ROWS(5),
  LIB_PDO_ROWS(6),
  LIB_PDO_ROWS(7),
};

const size_t g_param_table_count = sizeof(g_param_table) / sizeof(g_param_table[0]);

/** true once a restart was requested through sys.reboot or sys.factory_reset. */
static volatile bool s_reboot_requested;
/** true once a setting was changed that takes effect at the next start. */
static volatile bool s_restart_required;

/**
 * @brief  Copy a string into a parameter value.
 * @param  value  Destination.
 * @param  text   Source, terminated.
 * @return None
 */
static void put_str(param_value_t *value, const char *text)
{
  (void)snprintf(value->str, sizeof(value->str), "%s", text);
}

/**
 * @brief  Read a parameter of the system group.
 * @param  item      Item number.
 * @param  instance  Bit number + 1 for the health flag items, task position
 *                   + 1 for the task items, otherwise 0.
 * @param  value     Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE or ::PARAM_ERR_FAILED.
 */
static param_status_t read_sys(uint8_t item, uint8_t instance, param_value_t *value)
{
  const settings_t *settings;
  health_event_t event;
  health_task_info_t task;
  const char *name;

  if ((item >= 18U) && (item <= 21U))
  {
    uint32_t bit = (uint32_t)instance - 1U;

    if ((instance == 0U) || !health_event_get(bit, &event))
    {
      return PARAM_ERR_INSTANCE;
    }
    switch (item)
    {
      case 18U:
        name = health_flag_name(bit);
        put_str(value, (name != NULL) ? name : "");
        break;
      case 19U:
        value->u32 = event.count;
        break;
      case 20U:
        if (event.count == 0U)
        {
          return PARAM_ERR_UNAVAILABLE;
        }
        value->u32 = event.set_s;
        break;
      default:
        /* No clear time while the flag never was set or is still set. */
        if ((event.count == 0U) || ((health_get() & (1UL << bit)) != 0U))
        {
          return PARAM_ERR_UNAVAILABLE;
        }
        value->u32 = event.cleared_s;
        break;
    }
    return PARAM_OK;
  }
  if (item == 30U)
  {
    /* Empty text = no cause recorded for the flag. */
    if ((instance == 0U) || !health_detail_get((uint32_t)instance - 1U, value->str, sizeof(value->str)))
    {
      return PARAM_ERR_INSTANCE;
    }
    return PARAM_OK;
  }
  if ((item >= 23U) && (item <= 25U))
  {
    if (instance == 0U)
    {
      return PARAM_ERR_INSTANCE;
    }
    if (!health_task_get((uint8_t)(instance - 1U), &task))
    {
      return PARAM_ERR_UNAVAILABLE;
    }
    switch (item)
    {
      case 23U: put_str(value, task.name); break;
      case 24U: value->u32 = task.stack_free_bytes; break;
      default:  value->u32 = task.supervised ? 1U : 0U; break;
    }
    return PARAM_OK;
  }

  switch (item)
  {
    case 1U:  put_str(value, CFG_DEVICE_NAME); break;
    case 2U:  put_str(value, CFG_DEVICE_VENDOR); break;
    case 3U:  identity_hw_revision(value->str, sizeof(value->str)); break;
    case 4U:  put_str(value, CFG_FW_VERSION_STRING); break;
    case 5U:
      settings = settings_lock();
      put_str(value, settings->label);
      settings_unlock(false);
      break;
    case 6U:  value->u32 = bsp_uptime_s(); break;
    case 7U:  value->u32 = health_get(); break;
    case 8U:  value->u32 = bsp_reset_cause(); break;
    case 9U:  identity_serial(value->str, sizeof(value->str)); break;
    case 10U: value->u32 = settings_pending() ? 1U : 0U; break;
    case 14U: value->u32 = (uint32_t)xPortGetFreeHeapSize(); break;
    case 15U: value->u32 = (uint32_t)xPortGetMinimumEverFreeHeapSize(); break;
    case 16U: value->u32 = s_restart_required ? 1U : 0U; break;
    case 17U: value->u32 = health_history(); break;
    case 22U: value->u32 = health_task_count(); break;
    case 26U: value->u32 = bsp_i2c_error_count(); break;
    case 27U: value->u32 = bsp_smbus_error_count(); break;
    case 28U: value->u32 = (CFG_WATCHDOG_ENABLE != 0U) ? 1U : 0U; break;
    case 29U: value->u32 = (uint32_t)configTOTAL_HEAP_SIZE; break;
    case 33U: value->u32 = measurement_log_clearing() ? 1U : 0U; break;
    default:  return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the supply input group.
 * @param  item   Item number.
 * @param  value  Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE or ::PARAM_ERR_FAILED.
 */
static param_status_t read_in(uint8_t item, param_value_t *value)
{
  power_mon_data_t data;

  power_mon_get(&data);
  if (!data.valid && (item != 4U))
  {
    return PARAM_ERR_UNAVAILABLE;
  }
  switch (item)
  {
    case 1U: value->u32 = data.vin_mv; break;
    case 2U: value->i32 = data.input_ma; break;
    case 3U: value->u32 = data.input_mw; break;
    case 4U: value->u32 = data.pgood ? 1U : 0U; break;
    case 5U: value->u32 = data.ref_mv; break;
    default: return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Describe one power data object as text: "off",
 *         "fixed <mV> mV <mA> mA" or "pps <mV>-<mV> mV <mA> mA".
 * @param  value  Receives the text.
 * @param  image  PDO registers.
 * @param  index  PDO number 1..MPQ4242_PDO_COUNT.
 * @return None
 */
static void put_pdo(param_value_t *value, const uint8_t *image, uint8_t index)
{
  mpq4242_pdo_t pdo;

  if (!mpq4242_pdo_decode(image, index, &pdo) || (pdo.type == (uint8_t)MPQ4242_PDO_OFF))
  {
    put_str(value, "off");
  }
  else if (pdo.type == (uint8_t)MPQ4242_PDO_PPS)
  {
    (void)snprintf(value->str, sizeof(value->str), "pps %u-%u mV %u mA", (unsigned)pdo.min_voltage_mv,
                   (unsigned)pdo.voltage_mv, (unsigned)pdo.current_ma);
  }
  else
  {
    (void)snprintf(value->str, sizeof(value->str), "fixed %u mV %u mA", (unsigned)pdo.voltage_mv,
                   (unsigned)pdo.current_ma);
  }
}

/**
 * @brief  Read a field of a stored profile: largest power, current of PDO1 or
 *         a field of PDO2..PDO7. Used for the profile of a port and for the
 *         library profiles, which share the item numbers.
 * @param  image  Profile in register form.
 * @param  item   Item number.
 * @param  value  Receives the value.
 * @return true when the item is a profile field.
 */
static bool pdo_field_get(const uint8_t *image, uint8_t item, param_value_t *value)
{
  mpq4242_pdo_t pdo;

  if (item == PDO_ITEM_MAX_POWER)
  {
    value->u32 = mpq4242_pdo_image_max_power_mw(image);
    return true;
  }
  if (item == PDO_ITEM_PDO1_CURRENT)
  {
    (void)mpq4242_pdo_decode(image, 1U, &pdo);
    value->u32 = pdo.current_ma;
    return true;
  }
  if ((item < PD_ITEM_PDO2) || (item > PD_ITEM_PDO7_LAST))
  {
    return false;
  }
  (void)mpq4242_pdo_decode(image, (uint8_t)(2U + ((item - PD_ITEM_PDO2) / 4U)), &pdo);
  switch ((item - PD_ITEM_PDO2) % 4U)
  {
    case 0U: value->u32 = pdo.type; break;
    case 1U: value->u32 = pdo.voltage_mv; break;
    case 2U: value->u32 = pdo.min_voltage_mv; break;
    default: value->u32 = pdo.current_ma; break;
  }
  return true;
}

/**
 * @brief  Read a USB-PD parameter that is part of the stored configuration.
 * @param  item      Item number.
 * @param  instance  Port number.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_pd_settings(uint8_t item, uint8_t instance, param_value_t *value)
{
  const settings_t *settings = settings_lock();
  uint8_t index = (uint8_t)(instance - 1U);
  param_status_t status = PARAM_OK;

  if (item == 15U)
  {
    put_str(value, settings->pd_name[index]);
  }
  else if (item == 17U)
  {
    value->u32 = settings->pd_startup[index];
  }
  else if (item == PD_ITEM_SOURCE)
  {
    value->u32 = settings->pd_profile_source[index];
  }
  else if (item == 90U)
  {
    value->u32 = settings->pd_protection_mode[index];
  }
  else if (item >= PD_ITEM_PROT)
  {
    value->u32 = settings->pd_protection[index][item - PD_ITEM_PROT];
  }
  else if (item == 80U)
  {
    value->u32 = settings->pd_fault_recovery[index];
  }
  else if (item == 81U)
  {
    value->u32 = settings->pd_fault_retry_limit[index];
  }
  else if (item == 82U)
  {
    value->u32 = settings->pd_fault_retry_delay_s[index];
  }
  else if (item == 27U)
  {
    value->u32 = settings->pd_profile_mode[index];
  }
  else if (!pdo_field_get(settings->pd_profile[index], item, value))
  {
    status = PARAM_ERR_FAILED;
  }
  else
  {
    /* Profile field, read above. */
  }
  settings_unlock(false);
  return status;
}

/**
 * @brief  Read a parameter of the fault recorded for a port: the status
 *         registers with the fault bit and of the poll before, the phase of
 *         the connection, the measured VBUS, the uptime, and the output
 *         voltage and current limit settings with the profile in effect.
 * @param  item   Item number 86..89 or 93.
 * @param  fault  Recorded fault of the port.
 * @param  value  Receives the value.
 * @return ::PARAM_OK, or ::PARAM_ERR_UNAVAILABLE while no fault was recorded
 *         (VBUS: or not measured).
 */
static param_status_t read_pd_fault(uint8_t item, const pd_fault_snapshot_t *fault, param_value_t *value)
{
  if (!fault->valid || ((item == 88U) && !fault->vbus_valid))
  {
    return PARAM_ERR_UNAVAILABLE;
  }
  switch (item)
  {
    case 86U:
      (void)snprintf(value->str, sizeof(value->str), "S1 %02X S2 %02X S3 %02X, before %02X %02X, %ux",
                     (unsigned)fault->status[0], (unsigned)fault->status[1], (unsigned)fault->status[2],
                     (unsigned)fault->previous[0], (unsigned)fault->previous[1], (unsigned)fault->consecutive);
      break;
    case 87U: pd_ports_fault_phase_text(fault, value->str, sizeof(value->str)); break;
    case 88U: value->u32 = fault->vbus_mv; break;
    case 93U:
      (void)snprintf(value->str, sizeof(value->str), "VOUT %lu mV, limit %lu mA, %s profile",
                     (unsigned long)fault->vout_set_mv, (unsigned long)fault->iout_limit_ma,
                     fault->custom_profile ? "own" : "factory");
      break;
    default:  value->u32 = fault->uptime_s; break;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the USB-PD group.
 *
 * Values reported by the controller are only available while it answers
 * (a port that is off does not answer). The measured current and power of a
 * port do not exist on hardware revision 1.0.0 and are always reported as
 * not available.
 *
 * @param  item      Item number.
 * @param  instance  Port number, 0 for pd.count.
 * @param  value     Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE or ::PARAM_ERR_FAILED.
 */
static param_status_t read_pd(uint8_t item, uint8_t instance, param_value_t *value)
{
  pd_port_info_t port;
  uint32_t now = bsp_millis();

  if (item == 1U)
  {
    value->u32 = pd_ports_count();
    return PARAM_OK;
  }
  if (item == 95U)
  {
    value->u32 = CFG_PD_CURRENT_SOURCE;
    return PARAM_OK;
  }
  if ((item == 15U) || (item == 17U) || (item == 27U) || (item == 35U) || (item == 40U) ||
      (item == PD_ITEM_SOURCE) || ((item >= 80U) && (item <= 82U)) || (item == 90U) ||
      ((item >= PD_ITEM_PROT) && (item < (PD_ITEM_PROT + MPQ4242_PROTECTION_COUNT))) ||
      ((item >= PD_ITEM_PDO2) && (item <= PD_ITEM_PDO7_LAST)))
  {
    return read_pd_settings(item, instance, value);
  }
  if (!pd_ports_get(instance, &port))
  {
    return PARAM_ERR_FAILED;
  }

  /* Items that do not depend on an answer of the controller. */
  switch (item)
  {
    case 2U:  value->u32 = port.enabled ? 1U : 0U; return PARAM_OK;
    case 3U:  value->u32 = port.present ? 1U : 0U; return PARAM_OK;
    case 5U:
      if (!pd_port_output_on(&port))
      {
        value->u32 = 0U;
        return PARAM_OK;
      }
      if (!port.vbus_valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = port.vbus_mv;
      return PARAM_OK;
    case 10U: value->u32 = port.fault_events; return PARAM_OK;
    case 83U: value->u32 = port.fault_state; return PARAM_OK;
    case 84U: value->u32 = port.fault_retries; return PARAM_OK;
    case 85U: value->u32 = 0U; return PARAM_OK;
    case 86U:
    case 87U:
    case 88U:
    case 89U:
    case 93U:
      return read_pd_fault(item, &port.last_fault, value);
    case 91U: value->u32 = port.protection_state; return PARAM_OK;
    case 92U: value->u32 = 0U; return PARAM_OK;
    case 13U: value->u32 = port.comm_ok ? 1U : 0U; return PARAM_OK;
    case 16U:
      if (!port.output_valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = port.output_high ? 1U : 0U;
      return PARAM_OK;
    case 25U:
      if (!port.present)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      (void)snprintf(value->str, sizeof(value->str), "MPQ4242-%04u rev %u", (unsigned)port.otp_suffix,
                     (unsigned)port.otp_revision);
      return PARAM_OK;
    case 28U: value->u32 = port.profile_state; return PARAM_OK;
    case 32U: value->u32 = port.profile_writes; return PARAM_OK;
    case 33U:
      if (!port.vbus_valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = now - port.vbus_ms;
      return PARAM_OK;
    case 36U: value->u32 = port.profile_modified ? 1U : 0U; return PARAM_OK;
    case 37U:
    case 38U:
      if (!pd_port_output_on(&port))
      {
        value->u32 = 0U;
        return PARAM_OK;
      }
      /* No current sensor in the port outputs, no telemetry register in the
         controller. */
      return PARAM_ERR_UNAVAILABLE;
    default:
      break;
  }

  /* Read-back of the power data objects. */
  if ((item == 34U) || ((item >= PD_ITEM_ADVERTISED1) && (item < (PD_ITEM_ADVERTISED1 + MPQ4242_PDO_COUNT))))
  {
    if (!port.comm_ok || !port.advertised_valid)
    {
      return PARAM_ERR_UNAVAILABLE;
    }
    if (item == 34U)
    {
      value->u32 = mpq4242_pdo_image_max_power_mw(port.advertised);
    }
    else
    {
      put_pdo(value, port.advertised, (uint8_t)(1U + (item - PD_ITEM_ADVERTISED1)));
    }
    return PARAM_OK;
  }

  /* Everything below was reported by the controller in the last poll. */
  if (!port.comm_ok)
  {
    return PARAM_ERR_UNAVAILABLE;
  }
  switch (item)
  {
    case 4U:  value->u32 = port.status.attached ? 1U : 0U; break;
    case 6U:  value->u32 = port.status.contract_mw; break;
    case 7U:  value->u32 = port.status.pdo_index; break;
    case 8U:  value->u32 = port.status.pdo_is_pps ? 1U : 0U; break;
    case 9U:  value->u32 = port.status.fault ? 1U : 0U; break;
    case 11U:
      if (!port.status.max_request_valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = port.status.max_request_ma;
      break;
    case 12U: value->u32 = port.status.vout_register_mv; break;
    case 14U: value->u32 = port.status.current_limit ? 1U : 0U; break;
    case 18U:
      /* For a PPS contract the controller does not report the voltage the
         sink requested. */
      if (!port.contract.valid || !port.contract.voltage_valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = port.contract.voltage_mv;
      break;
    case 19U:
      if (!port.contract.valid || !port.advertised_valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = port.contract.current_ma;
      break;
    case 20U: value->u32 = port.status.cable_5a ? 1U : 0U; break;
    case 21U: value->u32 = port.status.mismatch ? 1U : 0U; break;
    case 22U: value->u32 = port.status.cc2_selected ? 1U : 0U; break;
    case 23U: value->u32 = (port.status.otw1 ? 1U : 0U) | (port.status.otw2 ? 2U : 0U); break;
    case 24U:
      (void)snprintf(value->str, sizeof(value->str), "%02X %02X %02X %02X", (unsigned)port.status.raw[0],
                     (unsigned)port.status.raw[1], (unsigned)port.status.raw[2], (unsigned)port.status.raw[3]);
      break;
    case 26U: value->u32 = now - port.status_ms; break;
    case 39U: value->u32 = port.status.short_vbatt ? 1U : 0U; break;
    case 41U: value->u32 = port.status.ntc_event ? 1U : 0U; break;
    case 42U: value->u32 = (port.status.vin_low1 ? 1U : 0U) | (port.status.vin_low2 ? 2U : 0U); break;
    default:  return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a rear USB-A parameter that is part of the stored
 *         configuration.
 * @param  item      Item number.
 * @param  instance  Port number.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_usba_settings(uint8_t item, uint8_t instance, param_value_t *value)
{
  const settings_t *settings = settings_lock();
  uint8_t index = (uint8_t)(instance - 1U);
  param_status_t status = PARAM_OK;

  switch (item)
  {
    case 7U:  put_str(value, settings->usba_name[index]); break;
    case 9U:  value->u32 = settings->usba_startup[index]; break;
    case 20U: value->u32 = settings->usba_voltage_high_mv[index]; break;
    case 21U: value->u32 = settings->usba_voltage_low_mv[index]; break;
    case 22U: value->i32 = settings->usba_current_high_ma[index]; break;
    case 23U: value->i32 = settings->usba_current_low_ma[index]; break;
    case 24U: value->u32 = settings->usba_alert_enable[index]; break;
    case 25U: value->u32 = settings->usba_current_sample_time[index]; break;
    case 26U: value->u32 = settings->usba_current_averaging[index]; break;
    case 27U: value->u32 = settings->usba_current_range[index]; break;
    case 28U: value->u32 = settings->usba_voltage_sample_time[index]; break;
    case 29U: value->u32 = settings->usba_voltage_averaging[index]; break;
    case 30U: value->u32 = settings->usba_fault_recovery[index]; break;
    case 31U: value->u32 = settings->usba_fault_retry_limit[index]; break;
    case 32U: value->u32 = settings->usba_fault_retry_delay_s[index]; break;
    case 33U: value->u32 = 0U; break;
    default:  status = PARAM_ERR_FAILED; break;
  }
  settings_unlock(false);
  return status;
}

/**
 * @brief  Read a parameter of the rear USB-A group.
 * @param  item      Item number.
 * @param  instance  Port number, 0 for the items without instance.
 * @param  value     Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE or ::PARAM_ERR_FAILED.
 */
static param_status_t read_usba(uint8_t item, uint8_t instance, param_value_t *value)
{
  usba_port_info_t port;

  switch (item)
  {
    case 1U:  value->u32 = usba_ports_count(); return PARAM_OK;
    case 15U: value->u32 = usba_ports_alert() ? 1U : 0U; return PARAM_OK;
    case 16U: value->u32 = usba_ports_monitor_ok() ? 1U : 0U; return PARAM_OK;
    default:  break;
  }
  if ((item == 7U) || (item == 9U) || (item >= 20U))
  {
    return read_usba_settings(item, instance, value);
  }
  if (!usba_ports_get(instance, &port))
  {
    return PARAM_ERR_FAILED;
  }
  switch (item)
  {
    case 2U:  value->u32 = port.enabled ? 1U : 0U; return PARAM_OK;
    case 3U:  value->u32 = port.fault ? 1U : 0U; return PARAM_OK;
    case 8U:  value->u32 = port.output_active ? 1U : 0U; return PARAM_OK;
    case 11U: value->u32 = port.limit_events; return PARAM_OK;
    case 12U: value->u32 = port.fault_events; return PARAM_OK;
    case 18U: value->u32 = port.fault_state; return PARAM_OK;
    case 19U: value->u32 = port.fault_retries; return PARAM_OK;
    case 17U: value->u32 = port.config_applied ? 1U : 0U; return PARAM_OK;
    case 4U:
    case 5U:
    case 6U:
      if (!usba_port_output_on(&port))
      {
        value->u32 = 0U;
        return PARAM_OK;
      }
      break;
    default:  break;
  }

  /* Everything below comes from the PAC1720. */
  if (!port.meas_valid)
  {
    return PARAM_ERR_UNAVAILABLE;
  }
  switch (item)
  {
    case 4U:  value->u32 = port.voltage_mv; break;
    case 5U:  value->i32 = port.current_ma; break;
    case 6U:  value->u32 = port.power_mw; break;
    case 10U: value->u32 = port.limit_status; break;
    case 13U: value->u32 = port.full_scale_ma; break;
    case 14U: value->u32 = bsp_millis() - port.meas_ms; break;
    default:  return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the management/front USB group.
 * @param  item   Item number.
 * @param  value  Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE or ::PARAM_ERR_FAILED.
 */
static param_status_t read_usb(uint8_t item, param_value_t *value)
{
  usb_status_t usb;
  power_mon_data_t data;
  uint32_t pool_size = 0U;
  uint32_t pool_free = 0U;
  uint32_t pool_min_free = 0U;
  bool pool_min_valid = false;

  if ((item >= 7U) && (item <= 9U))
  {
    if (!usb_role_pool_stats(&pool_size, &pool_free, &pool_min_free, &pool_min_valid) ||
        ((item == 8U) && !pool_min_valid))
    {
      return PARAM_ERR_UNAVAILABLE;
    }
    value->u32 = (item == 7U) ? pool_free : ((item == 8U) ? pool_min_free : pool_size);
    return PARAM_OK;
  }

  usb_role_get_status(&usb);
  switch (item)
  {
    case 1U: value->u32 = (uint32_t)usb.role; break;
    case 2U: value->u32 = usb.mgmt_attached ? 1U : 0U; break;
    case 3U:
      power_mon_get(&data);
      if (!data.valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = data.vbus_mgmt_mv;
      break;
    case 4U: value->u32 = usb.console_open ? 1U : 0U; break;
    case 5U: value->u32 = usb.stick_mounted ? 1U : 0U; break;
    case 6U: value->u32 = usb.front_fault ? 1U : 0U; break;
    default: return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the CAN group.
 * @param  item   Item number.
 * @param  value  Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE or ::PARAM_ERR_FAILED.
 */
static param_status_t read_can(uint8_t item, param_value_t *value)
{
  const settings_t *settings;
  bsp_can_status_t can;
  bsp_can_bitrates_t rates;
  power_mon_data_t data;

  /* Stored configuration. */
  if ((item == 1U) || (item == 4U) || (item == 5U) || (item == 14U) || (item == 15U) || (item == 24U))
  {
    settings = settings_lock();
    switch (item)
    {
      case 1U:  value->u32 = settings->can_node_id; break;
      case 4U:  value->u32 = settings->can_tx_fd; break;
      case 5U:  value->u32 = settings->can_status_period_ms; break;
      case 14U: value->u32 = settings->can_nominal_bitrate; break;
      case 15U: value->u32 = settings->can_data_bitrate; break;
      default:  value->u32 = settings->can_tx_brs; break;
    }
    settings_unlock(false);
    return PARAM_OK;
  }

  bsp_can_get_status(&can);
  switch (item)
  {
    case 2U:  value->u32 = can_bus_supply() ? 1U : 0U; break;
    case 3U:  value->u32 = can_bus_termination() ? 1U : 0U; break;
    case 6U:
      power_mon_get(&data);
      if (!data.valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->i32 = data.can_ma;
      break;
    case 7U:  value->u32 = can.bus_off ? 1U : 0U; break;
    case 8U:  value->u32 = can.tx_errors; break;
    case 9U:  value->u32 = can.rx_errors; break;
    case 10U: value->u32 = can.rx_frames; break;
    case 11U: value->u32 = can.tx_frames; break;
    case 12U: value->u32 = can_bus_peer_detected() ? 1U : 0U; break;
    case 13U:
      /* Calculated from the supply voltage: the connector voltage itself is
         not measured. */
      power_mon_get(&data);
      if (!data.valid)
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      value->u32 = (can_bus_supply() && (data.can_ma > 0))
                   ? (uint32_t)(((uint64_t)data.vin_mv * (uint32_t)data.can_ma) / 1000U)
                   : 0U;
      break;
    case 16U: bsp_can_get_bitrates(&rates); value->u32 = rates.nominal; break;
    case 17U: bsp_can_get_bitrates(&rates); value->u32 = rates.data; break;
    case 18U: value->u32 = can_bus_supply_actual() ? 1U : 0U; break;
    case 19U: value->u32 = can_bus_termination_actual() ? 1U : 0U; break;
    case 20U: value->u32 = can_bus_recoveries(); break;
    case 21U: value->u32 = can.rx_dropped; break;
    case 22U: value->u32 = can.error_passive ? 1U : 0U; break;
    case 23U: value->u32 = can.error_warning ? 1U : 0U; break;
    case 25U: bsp_can_get_bitrates(&rates); value->u32 = rates.nominal_sample_permille; break;
    case 26U: bsp_can_get_bitrates(&rates); value->u32 = rates.data_sample_permille; break;
    case 27U: value->u32 = can_bus_bitrate_fallback() ? 1U : 0U; break;
    default:  return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the network group.
 * @param  item   Item number.
 * @param  value  Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_net(uint8_t item, param_value_t *value)
{
  const settings_t *settings;
  net_status_t net;
  net_memory_t memory;

  if ((item >= 16U) && (item <= 23U))
  {
    if (!net_get_memory(&memory))
    {
      return PARAM_ERR_UNAVAILABLE;
    }
    switch (item)
    {
      case 16U: value->u32 = memory.heap_size; break;
      case 17U: value->u32 = memory.heap_used; break;
      case 18U: value->u32 = memory.heap_max_used; break;
      case 19U: value->u32 = memory.heap_errors; break;
      case 20U: value->u32 = memory.pbuf_count; break;
      case 21U: value->u32 = memory.pbuf_used; break;
      case 22U: value->u32 = memory.pbuf_max_used; break;
      default:  value->u32 = memory.pbuf_errors; break;
    }
    return PARAM_OK;
  }

  /* Stored configuration. */
  if ((item <= 6U) || (item == 13U) || (item == 15U))
  {
    settings = settings_lock();
    switch (item)
    {
      case 1U:  value->u32 = settings->net_dhcp; break;
      case 2U:  (void)memcpy(value->ip, settings->net_ip, 4U); break;
      case 3U:  (void)memcpy(value->ip, settings->net_mask, 4U); break;
      case 4U:  (void)memcpy(value->ip, settings->net_gateway, 4U); break;
      case 5U:  (void)memcpy(value->ip, settings->net_dns, 4U); break;
      case 6U:  put_str(value, settings->hostname); break;
      case 13U: value->u32 = settings->net_mdns; break;
      default:  value->u32 = settings->metrics_enable; break;
    }
    settings_unlock(false);
    return PARAM_OK;
  }

  net_get_status(&net);
  switch (item)
  {
    case 7U:
      (void)snprintf(value->str, sizeof(value->str), "%02X:%02X:%02X:%02X:%02X:%02X", (unsigned)net.mac[0],
                     (unsigned)net.mac[1], (unsigned)net.mac[2], (unsigned)net.mac[3], (unsigned)net.mac[4],
                     (unsigned)net.mac[5]);
      break;
    case 8U:  value->u32 = net.link_up ? 1U : 0U; break;
    case 9U:  value->u32 = net.speed_mbps; break;
    case 10U: (void)memcpy(value->ip, net.ip, 4U); break;
    case 11U: (void)memcpy(value->ip, net.mask, 4U); break;
    case 12U: (void)memcpy(value->ip, net.gateway, 4U); break;
    case 14U: value->u32 = net.full_duplex ? 1U : 0U; break;
    default:  return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the SNMP group.
 * @param  item   Item number.
 * @param  value  Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_snmp(uint8_t item, param_value_t *value)
{
  const settings_t *settings = settings_lock();
  param_status_t status = PARAM_OK;

  switch (item)
  {
    case 1U: put_str(value, settings->snmp_community_ro); break;
    case 2U: put_str(value, settings->snmp_community_rw); break;
    case 3U: value->u32 = settings->snmp_enable; break;
    default: status = PARAM_ERR_FAILED; break;
  }
  settings_unlock(false);
  return status;
}

/**
 * @brief  Read a parameter of the firmware update group.
 * @param  item      Item number.
 * @param  instance  Slot number + 1 for fw.slot_version, otherwise 0.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_fw(uint8_t item, uint8_t instance, param_value_t *value)
{
  fwup_status_t fw;
  uint32_t version;

  fw_update_get_status(&fw);
  switch (item)
  {
    case 1U: value->u32 = (uint32_t)fw.state; break;
    case 2U: value->u32 = fw.progress; break;
    case 3U: value->u32 = (uint32_t)fw.last_result; break;
    case 4U: put_str(value, fw_result_text(fw.last_result)); break;
    case 5U:
      if (!bsp_flash_boot_version(&version))
      {
        return PARAM_ERR_UNAVAILABLE;
      }
      (void)snprintf(value->str, sizeof(value->str), "%lu.%lu.%lu", (unsigned long)((version >> 16) & 0xFFU),
                     (unsigned long)((version >> 8) & 0xFFU), (unsigned long)(version & 0xFFU));
      break;
    case 7U:
      /* Empty text = no valid image in the slot. */
      if (fw_update_slot_version((uint8_t)(instance - 1U), &version))
      {
        (void)snprintf(value->str, sizeof(value->str), "%lu.%lu.%lu", (unsigned long)((version >> 16) & 0xFFU),
                       (unsigned long)((version >> 8) & 0xFFU), (unsigned long)(version & 0xFFU));
      }
      break;
    default: return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the calibration group.
 * @param  item      Item number.
 * @param  instance  Channel number, 1 = first channel.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_cal(uint8_t item, uint8_t instance, param_value_t *value)
{
  cal_info_t info;

  if (item == 6U)
  {
    value->u32 = calibration_factory_present() ? 1U : 0U;
    return PARAM_OK;
  }
  if ((instance == 0U) || !calibration_get((cal_channel_t)(instance - 1U), &info))
  {
    return PARAM_ERR_FAILED;
  }
  switch (item)
  {
    case 1U: (void)snprintf(value->str, sizeof(value->str), "%s, %s", info.name, info.unit); break;
    case 2U: value->i32 = info.raw; break;
    case 3U: value->i32 = info.value; break;
    case 4U: value->i32 = info.gain_ppm; break;
    case 5U: value->i32 = info.offset; break;
    default: return PARAM_ERR_FAILED;
  }
  return PARAM_OK;
}

/**
 * @brief  Read a parameter of the profile library group.
 * @param  item      Item number.
 * @param  instance  Profile number, 0 for pdlib.count.
 * @param  value     Receives the value.
 * @return ::PARAM_OK or ::PARAM_ERR_FAILED.
 */
static param_status_t read_pdlib(uint8_t item, uint8_t instance, param_value_t *value)
{
  const settings_t *settings;
  param_status_t status = PARAM_OK;

  if (item == 1U)
  {
    value->u32 = CFG_PD_LIBRARY_COUNT;
    return PARAM_OK;
  }
  if (item == 3U)
  {
    value->u32 = 0U;
    return PARAM_OK;
  }
  settings = settings_lock();
  if (item == 2U)
  {
    put_str(value, settings->pd_library_name[instance - 1U]);
  }
  else if (!pdo_field_get(settings->pd_library[instance - 1U], item, value))
  {
    status = PARAM_ERR_FAILED;
  }
  else
  {
    /* Profile field, read above. */
  }
  settings_unlock(false);
  return status;
}

/**
 * @brief  Read a value from the device function behind a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number, already checked.
 * @param  value     Receives the value.
 * @return ::PARAM_OK, ::PARAM_ERR_UNAVAILABLE, ::PARAM_ERR_INSTANCE or
 *         ::PARAM_ERR_FAILED.
 */
param_status_t param_table_read(const param_desc_t *desc, uint8_t instance, param_value_t *value)
{
  uint8_t item = PARAM_ITEM(desc->id);

  switch (PARAM_GROUP(desc->id))
  {
    case PG_SYS:  return read_sys(item, instance, value);
    case PG_IN:   return read_in(item, value);
    case PG_PD:   return read_pd(item, instance, value);
    case PG_USBA: return read_usba(item, instance, value);
    case PG_USB:  return read_usb(item, value);
    case PG_CAN:  return read_can(item, value);
    case PG_NET:  return read_net(item, value);
    case PG_SNMP: return read_snmp(item, value);
    case PG_FW:   return read_fw(item, instance, value);
    case PG_CAL:  return read_cal(item, instance, value);
    case PG_PDLIB: return read_pdlib(item, instance, value);
    case PG_AUTH:
      value->u32 = ((item == 1U) ? auth_enabled() : auth_password_is_set()) ? 1U : 0U;
      return PARAM_OK;
    default:      return PARAM_ERR_FAILED;
  }
}

/**
 * @brief  Copy a checked string value into a settings field.
 * @param  destination  Destination buffer.
 * @param  size         Size of the destination.
 * @param  text         Source, terminated.
 * @return None
 */
static void copy_str(char *destination, size_t size, const char *text)
{
  (void)strncpy(destination, text, size - 1U);
  destination[size - 1U] = '\0';
}

/**
 * @brief  Check a host name: letters, digits and hyphens, no hyphen at the
 *         ends.
 * @param  name  Host name.
 * @return true when the name is valid.
 */
static bool hostname_ok(const char *name)
{
  size_t length = strlen(name);

  if ((length == 0U) || (name[0] == '-') || (name[length - 1U] == '-'))
  {
    return false;
  }
  for (size_t i = 0U; i < length; i++)
  {
    char c = name[i];

    if (!(((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z')) || ((c >= '0') && (c <= '9')) || (c == '-')))
    {
      return false;
    }
  }
  return true;
}

/**
 * @brief  Change one field of a power data object in a stored profile. The
 *         object is checked as a whole (mpq4242_pdo_encode()); a change that
 *         makes it invalid is rejected and the profile is not changed.
 * @param  stored  Profile in register form; changed on success.
 * @param  index   PDO number 1..MPQ4242_PDO_COUNT.
 * @param  field   0 type, 1 voltage, 2 minimum voltage, 3 current.
 * @param  number  New value of the field.
 * @return true when the change was stored.
 */
static bool pdo_field_set(uint8_t *stored, uint8_t index, uint8_t field, uint32_t number)
{
  uint8_t image[MPQ4242_PDO_IMAGE_BYTES];
  mpq4242_pdo_t pdo;
  bool ok;

  (void)memcpy(image, stored, sizeof(image));
  ok = mpq4242_pdo_decode(image, index, &pdo);
  switch (field)
  {
    case 0U: pdo.type = (uint8_t)number; break;
    case 1U: pdo.voltage_mv = (uint16_t)number; break;
    case 2U: pdo.min_voltage_mv = (uint16_t)number; break;
    default: pdo.current_ma = (uint16_t)number; break;
  }
  ok = ok && mpq4242_pdo_encode(image, index, &pdo);
  if (ok)
  {
    (void)memcpy(stored, image, sizeof(image));
  }
  return ok;
}

/**
 * @brief  Change one field of a power data object in the stored profile of a
 *         port, see pdo_field_set(). A changed table no longer follows a
 *         library profile (pd.profile_source becomes 0).
 *
 * The change does not reach the controller before pd.profile_apply is
 * written. To change the kind of an object, switch it off first (type 0),
 * set its values, then set the new type.
 *
 * @param  instance  Port number.
 * @param  index     PDO number 1..MPQ4242_PDO_COUNT.
 * @param  field     0 type, 1 voltage, 2 minimum voltage, 3 current.
 * @param  number    New value of the field.
 * @return ::PARAM_OK or ::PARAM_ERR_VALUE.
 */
static param_status_t write_pd_pdo(uint8_t instance, uint8_t index, uint8_t field, uint32_t number)
{
  settings_t *settings = settings_edit();
  bool ok = pdo_field_set(settings->pd_profile[instance - 1U], index, field, number);

  if (ok)
  {
    settings->pd_profile_source[instance - 1U] = 0U;
  }
  settings_unlock(ok);
  return ok ? PARAM_OK : PARAM_ERR_VALUE;
}

/**
 * @brief  Let a port follow a library profile: the profile is copied into
 *         the stored profile of the port and the port is switched to its
 *         stored profile. 0 only ends the link; the table stays as it is.
 *         The copy reaches the controller with pd.profile_apply.
 * @param  instance  Port number.
 * @param  source    Library profile 1..CFG_PD_LIBRARY_COUNT, or 0.
 * @return ::PARAM_OK, or ::PARAM_ERR_VALUE for a profile that is not in use
 *         (no name).
 */
static param_status_t write_pd_source(uint8_t instance, uint32_t source)
{
  settings_t *settings = settings_edit();
  uint8_t index = (uint8_t)(instance - 1U);

  if ((source != 0U) && (settings->pd_library_name[source - 1U][0] == '\0'))
  {
    settings_unlock(false);
    return PARAM_ERR_VALUE;
  }
  settings->pd_profile_source[index] = (uint8_t)source;
  if (source != 0U)
  {
    (void)memcpy(settings->pd_profile[index], settings->pd_library[source - 1U], SETTINGS_PD_PROFILE_BYTES);
    settings->pd_profile_mode[index] = 1U;
  }
  settings_unlock(true);
  return PARAM_OK;
}

/**
 * @brief  Copy a library profile into the stored profile of every port that
 *         follows it and uses its stored profile, and apply it there.
 * @param  profile  Library profile 1..CFG_PD_LIBRARY_COUNT.
 * @return ::PARAM_OK, or ::PARAM_ERR_FAILED when a port could not take it.
 */
static param_status_t pdlib_apply(uint8_t profile)
{
  settings_t *settings = settings_edit();
  uint8_t ports = 0U;
  bool ok = true;

  for (uint8_t i = 0U; i < CFG_PD_PORT_COUNT; i++)
  {
    if ((settings->pd_profile_source[i] == profile) && (settings->pd_profile_mode[i] == 1U))
    {
      (void)memcpy(settings->pd_profile[i], settings->pd_library[profile - 1U], SETTINGS_PD_PROFILE_BYTES);
      ports |= (uint8_t)(1U << i);
    }
  }
  settings_unlock(ports != 0U);
  for (uint8_t i = 0U; i < CFG_PD_PORT_COUNT; i++)
  {
    if ((ports & (1U << i)) != 0U)
    {
      ok = pd_ports_profile_apply((uint8_t)(i + 1U)) && ok;
    }
  }
  return ok ? PARAM_OK : PARAM_ERR_FAILED;
}

/**
 * @brief  Write a parameter of the profile library group. A profile is in
 *         use while it has a name: writing a name to an unused profile adds
 *         it, writing an empty name removes it, and the ports that followed
 *         it keep their table as their own (pd.profile_source 0). A field of
 *         a profile is checked like a field of a port profile
 *         (pdo_field_set()); the ports that follow the profile keep their
 *         copy until pdlib.apply is written.
 * @param  item      Item number.
 * @param  instance  Profile number.
 * @param  value     New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE, ::PARAM_ERR_ACCESS or
 *         ::PARAM_ERR_FAILED.
 */
static param_status_t write_pdlib(uint8_t item, uint8_t instance, const param_value_t *value)
{
  settings_t *settings;
  bool ok;

  if (item == 2U)
  {
    settings = settings_edit();
    copy_str(settings->pd_library_name[instance - 1U], SETTINGS_NAME_MAX, value->str);
    if (settings->pd_library_name[instance - 1U][0] == '\0')
    {
      for (uint8_t i = 0U; i < CFG_PD_PORT_MAX; i++)
      {
        if (settings->pd_profile_source[i] == instance)
        {
          settings->pd_profile_source[i] = 0U;
        }
      }
    }
    settings_unlock(true);
    return PARAM_OK;
  }
  if (item == 3U)
  {
    return (value->u32 == 0U) ? PARAM_OK : pdlib_apply(instance);
  }
  if ((item != PDO_ITEM_PDO1_CURRENT) && ((item < PD_ITEM_PDO2) || (item > PD_ITEM_PDO7_LAST)))
  {
    return PARAM_ERR_ACCESS;
  }
  settings = settings_edit();
  if (item == PDO_ITEM_PDO1_CURRENT)
  {
    ok = pdo_field_set(settings->pd_library[instance - 1U], 1U, 3U, value->u32);
  }
  else
  {
    ok = pdo_field_set(settings->pd_library[instance - 1U], (uint8_t)(2U + ((item - PD_ITEM_PDO2) / 4U)),
                       (uint8_t)((item - PD_ITEM_PDO2) % 4U), value->u32);
  }
  settings_unlock(ok);
  return ok ? PARAM_OK : PARAM_ERR_VALUE;
}

/**
 * @brief  Write a parameter of the USB-PD group.
 * @param  item      Item number.
 * @param  instance  Port number.
 * @param  value     New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE, ::PARAM_ERR_ACCESS or
 *         ::PARAM_ERR_FAILED.
 */
static param_status_t write_pd(uint8_t item, uint8_t instance, const param_value_t *value)
{
  settings_t *settings;
  bool on = (value->u32 != 0U);

  if ((item >= PD_ITEM_PDO2) && (item <= PD_ITEM_PDO7_LAST))
  {
    return write_pd_pdo(instance, (uint8_t)(2U + ((item - PD_ITEM_PDO2) / 4U)), (uint8_t)((item - PD_ITEM_PDO2) % 4U),
                        value->u32);
  }
  if ((item >= PD_ITEM_PROT) && (item < (PD_ITEM_PROT + MPQ4242_PROTECTION_COUNT)))
  {
    settings = settings_edit();
    settings->pd_protection[instance - 1U][item - PD_ITEM_PROT] = (uint8_t)value->u32;
    settings_unlock(true);
    return PARAM_OK;
  }
  switch (item)
  {
    case 2U:
      return pd_ports_set_enable(instance, on) ? PARAM_OK : PARAM_ERR_FAILED;
    case 15U:
      settings = settings_edit();
      copy_str(settings->pd_name[instance - 1U], SETTINGS_NAME_MAX, value->str);
      settings_unlock(true);
      return PARAM_OK;
    case 17U:
      settings = settings_edit();
      settings->pd_startup[instance - 1U] = (uint8_t)value->u32;
      settings_unlock(true);
      return PARAM_OK;
    case 27U:
      settings = settings_edit();
      settings->pd_profile_mode[instance - 1U] = (uint8_t)value->u32;
      if (value->u32 == 0U)
      {
        /* The factory profile ends the link to a library profile. */
        settings->pd_profile_source[instance - 1U] = 0U;
      }
      settings_unlock(true);
      return PARAM_OK;
    case PD_ITEM_SOURCE:
      return write_pd_source(instance, value->u32);
    case 29U:
      return (!on || pd_ports_profile_apply(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    case 30U:
      return (!on || pd_ports_profile_copy(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    case 31U:
      return (!on || pd_ports_restart(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    case 94U:
      return (!on || pd_ports_hard_reset(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    case 80U:
      settings = settings_edit();
      settings->pd_fault_recovery[instance - 1U] = (uint8_t)value->u32;
      settings_unlock(true);
      return PARAM_OK;
    case 81U:
      settings = settings_edit();
      settings->pd_fault_retry_limit[instance - 1U] = (uint8_t)value->u32;
      settings_unlock(true);
      return PARAM_OK;
    case 82U:
      settings = settings_edit();
      settings->pd_fault_retry_delay_s[instance - 1U] = (uint16_t)value->u32;
      settings_unlock(true);
      return PARAM_OK;
    case 85U:
      return (!on || pd_ports_fault_clear(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    case 90U:
      settings = settings_edit();
      settings->pd_protection_mode[instance - 1U] = (uint8_t)value->u32;
      settings_unlock(true);
      return PARAM_OK;
    case 92U:
      return (!on || pd_ports_protection_copy(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    case 40U:
      return write_pd_pdo(instance, 1U, 3U, value->u32);
    default:
      return PARAM_ERR_ACCESS;
  }
}

/**
 * @brief  Alert enable bits of a channel configuration in the form of the
 *         settings: bit0 voltage limits, bit1 current limits.
 * @param  config  Channel configuration.
 * @return Value for settings_t::usba_alert_enable.
 */
static uint8_t number_alert(const pac1720_channel_config_t *config)
{
  return (uint8_t)((config->alert_voltage ? 0x01U : 0U) | (config->alert_current ? 0x02U : 0U));
}

/**
 * @brief  Write a parameter of the rear USB-A group. A monitor setting is
 *         stored only when the resulting channel configuration is valid
 *         (pac1720_config_valid()); it is then written to the PAC1720 by the
 *         power task.
 * @param  item      Item number.
 * @param  instance  Port number.
 * @param  value     New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE, ::PARAM_ERR_ACCESS or
 *         ::PARAM_ERR_FAILED.
 */
static param_status_t write_usba(uint8_t item, uint8_t instance, const param_value_t *value)
{
  settings_t *settings;
  settings_t *edit;
  pac1720_channel_config_t config;
  uint8_t index = (uint8_t)(instance - 1U);
  uint8_t number = (uint8_t)value->u32;
  bool ok;

  switch (item)
  {
    case 2U:
      return usba_ports_set_enable(instance, value->u32 != 0U) ? PARAM_OK : PARAM_ERR_FAILED;
    case 7U:
      settings = settings_edit();
      copy_str(settings->usba_name[index], SETTINGS_NAME_MAX, value->str);
      settings_unlock(true);
      return PARAM_OK;
    case 9U:
      settings = settings_edit();
      settings->usba_startup[index] = number;
      settings_unlock(true);
      return PARAM_OK;
    case 30U:
      settings = settings_edit();
      settings->usba_fault_recovery[index] = number;
      settings_unlock(true);
      return PARAM_OK;
    case 31U:
      settings = settings_edit();
      settings->usba_fault_retry_limit[index] = number;
      settings_unlock(true);
      return PARAM_OK;
    case 32U:
      settings = settings_edit();
      settings->usba_fault_retry_delay_s[index] = (uint16_t)value->u32;
      settings_unlock(true);
      return PARAM_OK;
    case 33U:
      return ((value->u32 == 0U) || usba_ports_fault_clear(instance)) ? PARAM_OK : PARAM_ERR_FAILED;
    default:
      break;
  }
  if ((item < 20U) || (item > 29U))
  {
    return PARAM_ERR_ACCESS;
  }

  /* Monitor configuration: try the change on the channel configuration
     first. */
  edit = settings_edit();
  (void)usba_ports_config_from_settings(edit, instance, &config);
  switch (item)
  {
    case 20U: config.voltage_high_mv = (uint16_t)value->u32; break;
    case 21U: config.voltage_low_mv = (uint16_t)value->u32; break;
    case 22U: config.current_high_ma = (int16_t)value->i32; break;
    case 23U: config.current_low_ma = (int16_t)value->i32; break;
    case 24U:
      config.alert_voltage = (number & 0x01U) != 0U;
      config.alert_current = (number & 0x02U) != 0U;
      break;
    case 25U: config.current_sample_time = number; break;
    case 26U: config.current_averaging = number; break;
    case 27U: config.current_range = number; break;
    case 28U: config.voltage_sample_time = number; break;
    default:  config.voltage_averaging = number; break;
  }
  ok = pac1720_config_valid(&config, CFG_PAC_SHUNT_UOHM);
  if (ok)
  {
    edit->usba_voltage_high_mv[index] = config.voltage_high_mv;
    edit->usba_voltage_low_mv[index] = config.voltage_low_mv;
    edit->usba_current_high_ma[index] = config.current_high_ma;
    edit->usba_current_low_ma[index] = config.current_low_ma;
    edit->usba_alert_enable[index] = number_alert(&config);
    edit->usba_current_sample_time[index] = config.current_sample_time;
    edit->usba_current_averaging[index] = config.current_averaging;
    edit->usba_current_range[index] = config.current_range;
    edit->usba_voltage_sample_time[index] = config.voltage_sample_time;
    edit->usba_voltage_averaging[index] = config.voltage_averaging;
  }
  settings_unlock(ok);
  if (!ok)
  {
    return PARAM_ERR_VALUE;
  }
  (void)usba_ports_apply_config(instance);
  return PARAM_OK;
}

/**
 * @brief  Write a parameter of the CAN group.
 * @param  item   Item number.
 * @param  value  New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE or ::PARAM_ERR_ACCESS.
 */
static param_status_t write_can(uint8_t item, const param_value_t *value)
{
  settings_t *settings;
  const settings_t *stored;
  bool on = (value->u32 != 0U);
  uint32_t nominal;
  uint32_t data;

  switch (item)
  {
    case 2U:
      can_bus_set_supply(on);
      return PARAM_OK;
    case 3U:
      can_bus_set_termination(on);
      return PARAM_OK;
    case 14U:
    case 15U:
      /* Takes effect at the next start: the peripheral accepts a new bit
         timing only while it is stopped. */
      stored = settings_lock();
      nominal = (item == 14U) ? value->u32 : stored->can_nominal_bitrate;
      data = (item == 15U) ? value->u32 : stored->can_data_bitrate;
      settings_unlock(false);
      if (!bsp_can_bitrates_supported(nominal, data))
      {
        return PARAM_ERR_VALUE;
      }
      settings = settings_edit();
      settings->can_nominal_bitrate = nominal;
      settings->can_data_bitrate = data;
      settings_unlock(true);
      s_restart_required = true;
      return PARAM_OK;
    default:
      break;
  }

  settings = settings_edit();
  switch (item)
  {
    case 1U:  settings->can_node_id = (uint8_t)value->u32; break;
    case 4U:  settings->can_tx_fd = on ? 1U : 0U; break;
    case 5U:  settings->can_status_period_ms = (uint16_t)value->u32; break;
    case 24U: settings->can_tx_brs = on ? 1U : 0U; break;
    default:
      settings_unlock(false);
      return PARAM_ERR_ACCESS;
  }
  settings_unlock(true);
  return PARAM_OK;
}

/**
 * @brief  Write a parameter of the network or the SNMP group. Address
 *         settings, host name and mDNS take effect at the next start; the
 *         SNMP and metrics switches and the community names at once.
 * @param  id     Parameter identifier.
 * @param  value  New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE or ::PARAM_ERR_ACCESS.
 */
static param_status_t write_net(uint16_t id, const param_value_t *value)
{
  settings_t *settings;
  bool on = (value->u32 != 0U);
  bool restart = true;

  if ((id == PARAM_ID(PG_NET, 6U)) && !hostname_ok(value->str))
  {
    return PARAM_ERR_VALUE;
  }
  settings = settings_edit();
  switch (id)
  {
    case PARAM_ID(PG_NET, 1U):  settings->net_dhcp = on ? 1U : 0U; break;
    case PARAM_ID(PG_NET, 2U):  (void)memcpy(settings->net_ip, value->ip, 4U); break;
    case PARAM_ID(PG_NET, 3U):  (void)memcpy(settings->net_mask, value->ip, 4U); break;
    case PARAM_ID(PG_NET, 4U):  (void)memcpy(settings->net_gateway, value->ip, 4U); break;
    case PARAM_ID(PG_NET, 5U):  (void)memcpy(settings->net_dns, value->ip, 4U); break;
    case PARAM_ID(PG_NET, 6U):  copy_str(settings->hostname, sizeof(settings->hostname), value->str); break;
    case PARAM_ID(PG_NET, 13U): settings->net_mdns = on ? 1U : 0U; break;
    case PARAM_ID(PG_NET, 15U):
      settings->metrics_enable = on ? 1U : 0U;
      restart = false;
      break;
    case PARAM_ID(PG_SNMP, 1U):
      copy_str(settings->snmp_community_ro, sizeof(settings->snmp_community_ro), value->str);
      restart = false;
      break;
    case PARAM_ID(PG_SNMP, 2U):
      copy_str(settings->snmp_community_rw, sizeof(settings->snmp_community_rw), value->str);
      restart = false;
      break;
    case PARAM_ID(PG_SNMP, 3U):
      settings->snmp_enable = on ? 1U : 0U;
      restart = false;
      break;
    default:
      settings_unlock(false);
      return PARAM_ERR_ACCESS;
  }
  settings_unlock(true);
  if (restart)
  {
    s_restart_required = true;
  }
  return PARAM_OK;
}

/**
 * @brief  Hand a value to the device function behind a parameter.
 * @param  desc      Parameter.
 * @param  instance  Instance number, already checked.
 * @param  value     New value, already range-checked.
 * @return ::PARAM_OK, ::PARAM_ERR_VALUE, ::PARAM_ERR_ACCESS,
 *         ::PARAM_ERR_INSTANCE or ::PARAM_ERR_FAILED.
 */
param_status_t param_table_write(const param_desc_t *desc, uint8_t instance, const param_value_t *value)
{
  settings_t *settings;
  bool on = (value->u32 != 0U);
  fw_result_t fw_result;
  cal_info_t cal;

  switch (PARAM_GROUP(desc->id))
  {
    case PG_PD:   return write_pd(PARAM_ITEM(desc->id), instance, value);
    case PG_PDLIB: return write_pdlib(PARAM_ITEM(desc->id), instance, value);
    case PG_USBA: return write_usba(PARAM_ITEM(desc->id), instance, value);
    case PG_CAN:  return write_can(PARAM_ITEM(desc->id), value);
    case PG_NET:
    case PG_SNMP: return write_net(desc->id, value);
    default:      break;
  }

  switch (desc->id)
  {
    /* -- System ------------------------------------------------------------- */
    case PARAM_ID(PG_SYS, 5U):
      settings = settings_edit();
      copy_str(settings->label, sizeof(settings->label), value->str);
      settings_unlock(true);
      return PARAM_OK;
    case PARAM_ID(PG_SYS, 11U):
      if (on)
      {
        settings_save_now();
      }
      return PARAM_OK;
    case PARAM_ID(PG_SYS, 12U):
      if (on)
      {
        settings_save_now();
        s_reboot_requested = true;
      }
      return PARAM_OK;
    case PARAM_ID(PG_SYS, 13U):
      if (on)
      {
        /* User configuration back to the defaults; the calibration goes
           back to the factory calibration. Factory information and the
           password record are not part of the user configuration. */
        settings_factory_reset();
        calibration_restore_factory();
        settings_save_now();
        s_reboot_requested = true;
      }
      return PARAM_OK;

    case PARAM_ID(PG_SYS, 31U):
      if (on)
      {
        health_history_clear();
      }
      return PARAM_OK;
    case PARAM_ID(PG_SYS, 32U):
      if (on && !measurement_log_request_clear())
      {
        return PARAM_ERR_FAILED;
      }
      return PARAM_OK;

    /* -- Firmware update: value = slot number + 1 --------------------------- */
    case PARAM_ID(PG_FW, 8U):
      fw_result = fw_update_request_install((uint8_t)(value->u32 - 1U));
      return (fw_result == FW_OK) ? PARAM_OK : PARAM_ERR_FAILED;
    case PARAM_ID(PG_FW, 9U):
      fw_result = fw_update_request_capture((uint8_t)(value->u32 - 1U));
      return (fw_result == FW_OK) ? PARAM_OK : PARAM_ERR_FAILED;

    /* -- Calibration -------------------------------------------------------- */
    case PARAM_ID(PG_CAL, 4U):
    case PARAM_ID(PG_CAL, 5U):
      if ((instance == 0U) || !calibration_get((cal_channel_t)(instance - 1U), &cal))
      {
        return PARAM_ERR_INSTANCE;
      }
      if (desc->id == PARAM_ID(PG_CAL, 4U))
      {
        cal.gain_ppm = value->i32;
      }
      else
      {
        cal.offset = value->i32;
      }
      return calibration_set((cal_channel_t)(instance - 1U), cal.gain_ppm, cal.offset) ? PARAM_OK : PARAM_ERR_VALUE;
    case PARAM_ID(PG_CAL, 7U):
      if (on)
      {
        calibration_restore_factory();
      }
      return PARAM_OK;

    default:
      return PARAM_ERR_ACCESS;
  }
}

/**
 * @brief  Tell whether a restart was requested by writing sys.reboot or
 *         sys.factory_reset. Polled by the supervisor task, which restarts
 *         the device after the settings were stored.
 * @param  None
 * @return true when a restart is due.
 */
bool param_table_reboot_requested(void)
{
  return s_reboot_requested;
}
