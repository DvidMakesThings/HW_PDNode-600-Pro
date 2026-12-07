/**
 * @file    settings.h
 * @brief   Persistent user configuration, stored in the AT24C256C EEPROM.
 *
 * The configuration is kept in RAM and written to the EEPROM as one record in
 * two alternating copies (see nvm_store.h), so a write that is interrupted by
 * a power loss leaves the previous configuration intact. When no valid copy
 * exists the defaults from CONFIG.h (part A) are used.
 *
 * Changes are written with a delay (CFG_SETTINGS_SAVE_DELAY_MS), so a burst of
 * changes causes a single EEPROM write. Measurements never cause a write.
 *
 * Layout rule: new members are appended at the end of ::settings_t and the
 * record version is incremented; a record written by an older firmware then
 * loads with defaults for the new members.
 */

#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

#include "CONFIG.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SETTINGS_LABEL_MAX      32U  /**< Device label including terminator. */
#define SETTINGS_HOSTNAME_MAX   32U  /**< Hostname including terminator. */
#define SETTINGS_COMMUNITY_MAX  24U  /**< SNMP community including terminator. */
#define SETTINGS_NAME_MAX       16U  /**< Port name including terminator. */
#define SETTINGS_CAL_CHANNELS   12U  /**< Number of calibration channels (see calibration.h): cal[], then cal_pd[]. */
#define SETTINGS_CAL_BASE_CHANNELS 8U /**< Calibration channels stored in cal[] (layout version 1). */
#define SETTINGS_CAL_PD_CHANNELS 4U  /**< Calibration channels stored in cal_pd[] (layout version 5): VBUS of PD ports 1..4. */
#define SETTINGS_PD_PROFILE_BYTES 22U /**< Stored power profile of one port: MPQ4242 registers 00h..15h. */
#define SETTINGS_PD_PROTECTION_COUNT 13U /**< Stored protection settings of one port, see mpq4242_protection_t. */

/** Start-up behaviour of a power port (settings_t::pd_startup,
 *  settings_t::usba_startup). */
typedef enum
{
  PORT_STARTUP_OFF = 0,   /**< Off after every start. */
  PORT_STARTUP_ON = 1,    /**< On after every start. */
  PORT_STARTUP_LAST = 2   /**< State the port had when it was last switched. */
} port_startup_t;

/** Calibration coefficients of one measurement channel:
 *  calibrated = raw * gain_ppm / 1000000 + offset. */
typedef struct
{
  int32_t gain_ppm;  /**< Gain in parts per million, 1000000 = 1.0. */
  int32_t offset;    /**< Offset in the unit of the measurement (mV or mA). */
} settings_cal_t;

/** User configuration. All members have a default in CONFIG.h, part A. */
typedef struct
{
  /* Layout version 1 */
  char     label[SETTINGS_LABEL_MAX];              /**< Free-text device label. */
  uint8_t  pd_enable_mask;                         /**< Enabled USB-PD ports, bit0 = port 1. */
  uint8_t  usba_enable_mask;                       /**< Enabled rear USB-A ports, bit0 = port 1. */
  uint8_t  can_node_id;                            /**< CAN node address 1..127. */
  uint8_t  can_supply;                             /**< 1 = CAN connector supply on. */
  uint8_t  can_termination;                        /**< 1 = CAN termination connected. */
  uint8_t  can_tx_fd;                              /**< 1 = transmit CAN FD frames, 0 = Classic CAN. */
  uint16_t can_status_period_ms;                   /**< Status broadcast period, 0 = off. */
  uint8_t  net_dhcp;                               /**< 1 = DHCP, 0 = static address. */
  uint8_t  net_ip[4];                              /**< Static IPv4 address. */
  uint8_t  net_mask[4];                            /**< Static netmask. */
  uint8_t  net_gateway[4];                         /**< Static gateway. */
  uint8_t  net_dns[4];                             /**< Static DNS server. */
  char     hostname[SETTINGS_HOSTNAME_MAX];        /**< Hostname and mDNS name. */
  char     snmp_community_ro[SETTINGS_COMMUNITY_MAX]; /**< SNMP read community. */
  char     snmp_community_rw[SETTINGS_COMMUNITY_MAX]; /**< SNMP write community. */
  uint8_t  reserved1[3];                           /**< 0; keeps the following members aligned. */
  char     pd_name[CFG_PD_PORT_MAX][SETTINGS_NAME_MAX];     /**< Names of the USB-PD ports. */
  char     usba_name[CFG_USBA_PORT_COUNT][SETTINGS_NAME_MAX]; /**< Names of the rear USB-A ports. */
  settings_cal_t cal[SETTINGS_CAL_BASE_CHANNELS];  /**< Active calibration coefficients of the first channels. */

  /* Layout version 2 */
  uint8_t  pd_startup[CFG_PD_PORT_MAX];            /**< Start-up behaviour of the USB-PD ports: 0 off, 1 on, 2 last state. */
  uint8_t  pd_profile_mode[CFG_PD_PORT_MAX];       /**< Power profile mode: 0 factory configuration, 1 stored profile. */
  uint8_t  pd_profile[CFG_PD_PORT_MAX][SETTINGS_PD_PROFILE_BYTES]; /**< Stored profile in register form, see mpq4242.h. */
  uint8_t  usba_startup[CFG_USBA_PORT_COUNT];      /**< Start-up behaviour of the rear USB-A ports: 0 off, 1 on, 2 last state. */
  uint8_t  usba_alert_enable[CFG_USBA_PORT_COUNT];        /**< Limits that drive PAC_ALERT: bit0 voltage, bit1 current. */
  uint8_t  usba_current_sample_time[CFG_USBA_PORT_COUNT]; /**< PAC1720 current sampling time, register code 0..7. */
  uint8_t  usba_current_averaging[CFG_USBA_PORT_COUNT];   /**< PAC1720 current averaging, register code 0..3. */
  uint8_t  usba_current_range[CFG_USBA_PORT_COUNT];       /**< PAC1720 sense range, register code 0..3. */
  uint8_t  usba_voltage_sample_time[CFG_USBA_PORT_COUNT]; /**< PAC1720 voltage sampling time, register code 0..3. */
  uint8_t  usba_voltage_averaging[CFG_USBA_PORT_COUNT];   /**< PAC1720 voltage averaging, register code 0..3. */
  uint16_t usba_voltage_high_mv[CFG_USBA_PORT_COUNT]; /**< Upper voltage limit of the monitor. */
  uint16_t usba_voltage_low_mv[CFG_USBA_PORT_COUNT];  /**< Lower voltage limit of the monitor. */
  int16_t  usba_current_high_ma[CFG_USBA_PORT_COUNT]; /**< Upper current limit of the monitor. */
  int16_t  usba_current_low_ma[CFG_USBA_PORT_COUNT];  /**< Lower current limit of the monitor. */
  uint32_t can_nominal_bitrate;                    /**< CAN nominal bit rate in bit/s, 0 = generated bit timing. */
  uint32_t can_data_bitrate;                       /**< CAN FD data bit rate in bit/s, 0 = generated bit timing. */
  uint8_t  net_mdns;                               /**< 1 = mDNS responder on. */
  uint8_t  snmp_enable;                            /**< 1 = SNMP agent on. */
  uint8_t  metrics_enable;                         /**< 1 = Prometheus endpoint on. */
  uint8_t  can_tx_brs;                             /**< 1 = CAN FD frames are sent with bit-rate switching. */

  /* Layout version 3 */
  uint8_t  pd_fault_recovery[CFG_PD_PORT_MAX];     /**< Fault recovery of the USB-PD ports: 0 manual, 1 automatic. */
  uint8_t  pd_fault_retry_limit[CFG_PD_PORT_MAX];  /**< Largest number of automatic retries, 0 = no limit. */
  uint16_t pd_fault_retry_delay_s[CFG_PD_PORT_MAX]; /**< Time the output stays off before a retry. */
  uint8_t  usba_fault_recovery[CFG_USBA_PORT_COUNT];    /**< Fault recovery of the rear USB-A ports: 0 manual, 1 automatic. */
  uint8_t  usba_fault_retry_limit[CFG_USBA_PORT_COUNT]; /**< Largest number of automatic retries, 0 = no limit. */
  uint16_t usba_fault_retry_delay_s[CFG_USBA_PORT_COUNT]; /**< Time the output stays off before a retry. */
  uint8_t  pd_protection_mode[CFG_PD_PORT_MAX];    /**< Protection settings: 0 the controller keeps its own, 1 the stored ones are written. */
  uint8_t  pd_protection[CFG_PD_PORT_MAX][SETTINGS_PD_PROTECTION_COUNT]; /**< Stored protection settings as register codes, see mpq4242.h. */

  /* Layout version 4 */
  char     pd_library_name[CFG_PD_LIBRARY_COUNT][SETTINGS_NAME_MAX]; /**< Names of the library profiles. */
  uint8_t  pd_library[CFG_PD_LIBRARY_COUNT][SETTINGS_PD_PROFILE_BYTES]; /**< Library profiles in register form. */
  uint8_t  pd_profile_source[CFG_PD_PORT_MAX];     /**< Library profile a port's stored profile was taken from, 1..CFG_PD_LIBRARY_COUNT; 0 = own table. */

  /* Layout version 5 */
  settings_cal_t cal_pd[SETTINGS_CAL_PD_CHANNELS]; /**< Active calibration coefficients of the PD port VBUS channels. */
} settings_t;

/**
 * @brief  Create the settings mutex and load the defaults. Call once before
 *         the scheduler starts.
 * @param  None
 * @return None
 */
void settings_init(void);

/**
 * @brief  Load the configuration from the EEPROM. Needs the I2C bus, so it is
 *         called from a task.
 * @param  None
 * @return true when a valid record was found; false when the defaults stay
 *         in effect.
 */
bool settings_load(void);

/**
 * @brief  Copy the current configuration.
 * @param  out  Receives the configuration.
 * @return None
 */
void settings_get(settings_t *out);

/**
 * @brief  Replace the configuration. It is written to the EEPROM by
 *         settings_process() when it differs from the stored one.
 * @param  in  New configuration.
 * @return None
 */
void settings_set(const settings_t *in);

/**
 * @brief  Take the settings mutex and give read access to the configuration
 *         without copying it. Every call must be followed by
 *         settings_unlock(false). The caller must not block while it holds
 *         the configuration.
 * @param  None
 * @return The configuration; valid until settings_unlock().
 */
const settings_t *settings_lock(void);

/**
 * @brief  Take the settings mutex and give write access to the configuration
 *         without copying it. Every call must be followed by
 *         settings_unlock(); pass true when a member was changed. The caller
 *         must not block while it holds the configuration.
 * @param  None
 * @return The configuration; valid until settings_unlock().
 */
settings_t *settings_edit(void);

/**
 * @brief  Release the configuration taken with settings_lock() or
 *         settings_edit().
 * @param  changed  true = the configuration was modified; it is then written
 *                  to the EEPROM by settings_process() after the save delay.
 * @return None
 */
void settings_unlock(bool changed);

/**
 * @brief  Request an immediate write at the next settings_process() call.
 * @param  None
 * @return None
 */
void settings_save_now(void);

/**
 * @brief  Restore the defaults of CONFIG.h and request a write. Factory
 *         information, factory calibration and the stored password are kept
 *         in records of their own and are not touched.
 * @param  None
 * @return None
 */
void settings_factory_reset(void);

/**
 * @brief  Write pending changes to the EEPROM. Called periodically from the
 *         power task.
 * @param  None
 * @return None
 */
void settings_process(void);

/**
 * @brief  State of the configuration in RAM.
 * @param  None
 * @return true while changes wait to be written to the EEPROM.
 */
bool settings_pending(void);

#ifdef __cplusplus
}
#endif

#endif /* SETTINGS_H */
