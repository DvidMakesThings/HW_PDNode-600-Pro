/**
 * @file    param_table.h
 * @brief   Parameter groups of the PDNode-Mini and the identifiers that the
 *          interfaces refer to directly.
 *
 * The complete list of parameters is the table in param_table.c.
 */

#ifndef PARAM_TABLE_H
#define PARAM_TABLE_H

#include <stdbool.h>

#include "param.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Parameter groups; the number is part of the SNMP OID and the CAN address. */
#define PG_SYS    1U  /**< Device identity, health, restart. */
#define PG_IN     2U  /**< Supply input measurements. */
#define PG_PD     3U  /**< USB-PD ports. */
#define PG_USBA   4U  /**< Rear USB-A power ports. */
#define PG_USB    5U  /**< Management and front USB. */
#define PG_CAN    6U  /**< CAN interface. */
#define PG_NET    7U  /**< Network. */
#define PG_SNMP   8U  /**< SNMP agent. */
#define PG_FW     9U  /**< Firmware update. */
#define PG_CAL    10U /**< Calibration. */
#define PG_AUTH   11U /**< Password protection of the web interface. */
#define PG_PDLIB  12U /**< USB-PD profile library. */

/* Identifiers used by the compact CAN status broadcast. */
#define PARAM_ID_SYS_HEALTH     PARAM_ID(PG_SYS, 7U)
#define PARAM_ID_IN_VOLTAGE     PARAM_ID(PG_IN, 1U)
#define PARAM_ID_IN_CURRENT     PARAM_ID(PG_IN, 2U)

/**
 * @brief  Tell whether a restart was requested by writing sys.reboot or
 *         sys.factory_reset. Polled by the supervisor task, which restarts
 *         the device after the settings were stored.
 * @param  None
 * @return true when a restart is due.
 */
bool param_table_reboot_requested(void);

#ifdef __cplusplus
}
#endif

#endif /* PARAM_TABLE_H */
