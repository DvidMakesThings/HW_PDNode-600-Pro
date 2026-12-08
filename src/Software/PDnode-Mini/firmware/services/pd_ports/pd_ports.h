/**
 * @file    pd_ports.h
 * @brief   USB-PD port manager: enable control, start-up behaviour, power
 *          profiles and status of the MPQ4242 source controllers.
 *
 * Port numbers are 1-based, as printed on the enclosure. Port n uses
 * TCA9548A channel n-1 and MCP23017 output GPB(n-1).
 *
 * Measured and negotiated values are kept apart:
 *  - measured:   the VBUS voltage of the port, read through the analog
 *                multiplexer by the board ADC (pd_port_info_t::vbus_mv);
 *  - negotiated: what the controller reports about the PD contract
 *                (pd_port_info_t::status and pd_port_info_t::contract).
 * The MPQ4242 has no register for the output current, and the board has no
 * current sensor in the port outputs: a measured port current or power does
 * not exist on hardware revision 1.0.0. Negotiated values are never used in
 * its place.
 *
 * Controller access. The enable input of an MPQ4242 also switches its I2C
 * interface: a port that is off does not answer. Such a port is reported as
 * "not reachable", not as a communication fault. After a port is switched on
 * the controller is given CFG_PD_CONTROLLER_START_MS before a missing answer
 * counts as a fault.
 *
 * Power profiles. Each port is in one of two modes (settings, per port):
 *  - factory: the firmware does not write the power data objects; the
 *             controller advertises what its OTP memory holds (45 W on the
 *             MPQ4242-0001);
 *  - custom:  the stored profile is written to the controller. The registers
 *             are volatile, so the firmware reads them back periodically and
 *             writes the profile again whenever they differ: after the
 *             controller was switched on, after a power cycle and after a
 *             controller reset.
 * Mode and profile are edited in the settings and take effect at start-up and
 * when pd_ports_profile_apply() is called, so that a profile is changed in
 * one step and an attached device renegotiates once.
 * pd_ports_read_reg() returns STATUS1 and STATUS2 from the last poll, because
 * the device clears them when they are read.
 */

#ifndef PD_PORTS_H
#define PD_PORTS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fault_recovery.h"
#include "mpq4242.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Power profile mode of a port. */
typedef enum
{
  PD_PROFILE_MODE_FACTORY = 0, /**< Controller keeps its own (OTP) configuration. */
  PD_PROFILE_MODE_CUSTOM = 1   /**< The stored profile is written to the controller. */
} pd_profile_mode_t;

/** State of the power profile of a port. */
typedef enum
{
  PD_PROFILE_STATE_FACTORY = 0, /**< Factory mode: nothing was written by the firmware. */
  PD_PROFILE_STATE_APPLIED = 1, /**< The controller holds the stored profile (read back). */
  PD_PROFILE_STATE_PENDING = 2, /**< Custom mode, controller not reachable yet. */
  PD_PROFILE_STATE_FAILED = 3   /**< Writing or reading back the profile failed. */
} pd_profile_state_t;

/** Phase of the connection in which a controller reported a fault. */
typedef enum
{
  PD_FAULT_PHASE_NO_SINK = 0,   /**< No sink attached. */
  PD_FAULT_PHASE_ATTACH,        /**< Sink attached within CFG_PD_FAULT_PHASE_MS, no contract yet. */
  PD_FAULT_PHASE_NEGOTIATION,   /**< Sink attached for longer, still no contract. */
  PD_FAULT_PHASE_TRANSITION,    /**< The selected power data object changed within CFG_PD_FAULT_PHASE_MS:
                                     VBUS moves to the new voltage. */
  PD_FAULT_PHASE_CONTRACT       /**< Contract stable for CFG_PD_FAULT_PHASE_MS or longer. */
} pd_fault_phase_t;

/** State of a port at the last poll that read STATUS1.FAULT, taken before the
 *  firmware reacts to the fault. */
typedef struct
{
  bool     valid;           /**< A fault was recorded since start-up. */
  uint8_t  status[3];       /**< STATUS1, STATUS2, STATUS3 as read with the fault bit. */
  uint8_t  previous[2];     /**< STATUS1, STATUS2 of the poll before; 0 when there was none. */
  uint8_t  phase;           /**< ::pd_fault_phase_t. */
  uint8_t  pdo_index;       /**< Selected object at the fault, 0 = no contract. */
  uint8_t  previous_pdo;    /**< Selected object before the last change. */
  bool     vbus_valid;      /**< vbus_mv holds a measurement. */
  uint32_t vbus_mv;         /**< Measured VBUS in the poll of the fault. */
  uint32_t enable_ms;       /**< Time since the output was switched on. */
  uint32_t attach_ms;       /**< Time since the sink attached; 0 when none is attached. */
  uint32_t change_ms;       /**< Time since the selected object changed last. */
  uint32_t uptime_s;        /**< Uptime at the fault. */
  uint8_t  consecutive;     /**< Polls in a row that read the fault bit, up to this one. */
  uint32_t vout_set_mv;     /**< Output voltage setting (VOUT_H/VOUT_L) at the fault. */
  uint32_t iout_limit_ma;   /**< Constant-current limit at the fault: IOUT_LIM converted to the fitted shunt
                                 (CFG_PD_SHUNT_UOHM). */
  bool     custom_profile;  /**< The firmware had written its stored profile (custom mode). */
} pd_fault_snapshot_t;

/** State of one USB-PD port. Members marked "negotiated" are reported by the
 *  controller; "measured" members come from the board. */
typedef struct
{
  bool               present;          /**< An MPQ4242 was identified on this port since start-up. */
  bool               enabled;          /**< Requested state of the enable output. */
  bool               output_valid;     /**< output_high holds a reading. */
  bool               output_high;      /**< Level of the enable pin read back from the port expander. */
  bool               comm_ok;          /**< The last status poll succeeded. */
  uint32_t           status_ms;        /**< bsp_millis() of the last successful status poll. */
  mpq4242_status_t   status;           /**< Negotiated: decoded controller status of the last poll. */
  mpq4242_contract_t contract;         /**< Negotiated: contract values derived from the status. */
  bool               vbus_valid;       /**< vbus_mv holds a measurement. */
  uint32_t           vbus_mv;          /**< Measured: VBUS through the analog multiplexer in mV. */
  uint32_t           vbus_ms;          /**< bsp_millis() of the last VBUS measurement. */
  uint32_t           fault_events;     /**< Number of polls that reported a fault since start-up. */
  uint8_t            fault_state;      /**< ::fault_recovery_state_t. */
  uint8_t            fault_retries;    /**< Automatic retries since the counter was cleared. */
  uint8_t            protection_state; /**< State of the protection settings, ::pd_profile_state_t. */
  uint8_t            otp_suffix;       /**< ID1 of the controller: 0 = -0000, 1 = -0001. */
  uint8_t            otp_revision;     /**< ID2 of the controller. */
  bool               advertised_valid; /**< advertised holds registers read from the controller. */
  uint8_t            advertised[MPQ4242_PDO_IMAGE_BYTES]; /**< Registers 00h..15h of the controller. */
  uint8_t            profile_state;    /**< ::pd_profile_state_t. */
  bool               profile_modified; /**< The stored mode or profile differs from the one in effect:
                                            pd_ports_profile_apply() has not been called since the change. */
  uint32_t           profile_writes;   /**< Number of times the profile was written since start-up. */
  pd_fault_snapshot_t last_fault;      /**< State at the last poll that read the fault bit. */
} pd_port_info_t;

/**
 * @brief  Tell whether the output of a port is on: requested on and, once read
 *         back, the enable pin is high. A port held off by fault recovery is off.
 *         Measurements of a port that is off are reported as 0 and not logged.
 * @param  port  Snapshot from pd_ports_get().
 * @return true while the output is on.
 */
static inline bool pd_port_output_on(const pd_port_info_t *port)
{
  return port->enabled && (!port->output_valid || port->output_high);
}

/**
 * @brief  Create the data mutex. Must be called before the scheduler starts.
 * @param  None
 * @return None
 */
void pd_ports_init(void);

/**
 * @brief  Bring up the port expander and the I2C switch and set the enable
 *         outputs according to the start-up behaviour of each port. Called
 *         once from the power task. The controllers are contacted by
 *         pd_ports_poll().
 * @param  None
 * @return true when expander and switch answered.
 */
bool pd_ports_start(void);

/**
 * @brief  One pass over all ports: read back the enable outputs, poll the
 *         controllers, measure VBUS, keep the power profiles applied, try to
 *         recover expander and switch, and update the health flags. Called
 *         periodically from the power task.
 * @param  None
 * @return None
 */
void pd_ports_poll(void);

/**
 * @brief  Number of ports managed (CFG_PD_PORT_COUNT).
 * @param  None
 * @return Port count.
 */
uint8_t pd_ports_count(void);

/**
 * @brief  Copy the state of one port.
 * @param  port  Port number 1..pd_ports_count().
 * @param  out   Receives the state.
 * @return true when the port exists.
 */
bool pd_ports_get(uint8_t port, pd_port_info_t *out);

/**
 * @brief  Describe when a fault was reported, for example
 *         "PDO1>PDO4 +120ms, on +1650ms" or "negotiation, attach +180ms".
 * @param  fault  Recorded fault.
 * @param  text   Receives the text.
 * @param  size   Size of the buffer.
 * @return None
 */
void pd_ports_fault_phase_text(const pd_fault_snapshot_t *fault, char *text, size_t size);

/**
 * @brief  Switch a port on or off and store the new state in the settings.
 * @param  port    Port number 1..pd_ports_count().
 * @param  enable  true = port enabled.
 * @return true when the enable output was changed.
 */
bool pd_ports_set_enable(uint8_t port, bool enable);

/**
 * @brief  Restart the controller of a port: its enable input is driven low
 *         for CFG_PD_RESTART_OFF_MS and then returns to the requested state.
 *         The sequence runs in pd_ports_poll(); this function only requests
 *         it.
 * @param  port  Port number 1..pd_ports_count().
 * @return true when the request was accepted.
 */
bool pd_ports_restart(uint8_t port);

/**
 * @brief  Send a USB PD hard reset to the device on a port: the device starts
 *         the negotiation again. Sent at the next poll while the controller
 *         answers; this function only requests it.
 * @param  port  Port number 1..pd_ports_count().
 * @return true when the request was accepted.
 */
bool pd_ports_hard_reset(uint8_t port);

/**
 * @brief  Clear the fault of a port (manual recovery): the output returns to
 *         the requested state at the next poll and the retry counter starts
 *         at 0. Switching the port with pd_ports_set_enable() does the same.
 * @param  port  Port number 1..pd_ports_count().
 * @return true when the request was accepted.
 */
bool pd_ports_fault_clear(uint8_t port);

/**
 * @brief  Copy the protection settings the controller holds into the stored
 *         settings of the port. Runs at the next poll in which the
 *         controller answers.
 * @param  port  Port number 1..pd_ports_count().
 * @return true when the request was accepted.
 */
bool pd_ports_protection_copy(uint8_t port);

/**
 * @brief  Put the stored profile mode and profile of a port into effect.
 *
 * Custom mode: the profile is written to the controller at the next poll,
 * also when the registers already match, and the controller sends its
 * capabilities again. Change from custom to factory mode: the controller is
 * restarted through its enable input, so that it loads its own configuration
 * again.
 *
 * @param  port  Port number 1..pd_ports_count().
 * @return true when the request was accepted.
 */
bool pd_ports_profile_apply(uint8_t port);

/**
 * @brief  Copy the power data objects last read from the controller of a
 *         port into its stored profile, as a starting point for a custom
 *         profile.
 * @param  port  Port number 1..pd_ports_count().
 * @return true when registers of the controller were available.
 */
bool pd_ports_profile_copy(uint8_t port);

/**
 * @brief  Read a register of the controller of one port (diagnostics).
 * @param  port   Port number 1..pd_ports_count().
 * @param  reg    Register address.
 * @param  value  Receives the register content.
 * @return true on success.
 */
bool pd_ports_read_reg(uint8_t port, uint8_t reg, uint8_t *value);

/**
 * @brief  State of the port expander and the I2C switch.
 * @param  None
 * @return true while both answer.
 */
bool pd_ports_hardware_ok(void);

#ifdef __cplusplus
}
#endif

#endif /* PD_PORTS_H */
