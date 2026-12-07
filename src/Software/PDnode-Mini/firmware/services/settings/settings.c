/**
 * @file    settings.c
 * @brief   Persistent user configuration, stored in the AT24C256C EEPROM.
 */

#include "settings.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_system.h"
#include "health.h"
#include "mpq4242.h"
#include "nvm_store.h"
#include "syslog.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "task.h"

#define RECORD_MAGIC    0x4D4E4450UL  /**< "PDNM", marks the user configuration record. */
#define RECORD_VERSION  5U            /**< Layout version of ::settings_t. */

_Static_assert(SETTINGS_PD_PROFILE_BYTES == MPQ4242_PDO_IMAGE_BYTES, "stored profile size differs from the register block");
_Static_assert(SETTINGS_PD_PROTECTION_COUNT == MPQ4242_PROTECTION_COUNT, "stored protection settings differ from the driver");
_Static_assert((sizeof(settings_t) % 4U) == 0U, "settings_t must not end with padding");
_Static_assert((sizeof(settings_t) + 16U) <= CFG_SETTINGS_AREA_SIZE, "configuration record exceeds its EEPROM area");
_Static_assert((sizeof(settings_t) + 16U) <= CFG_NVM_RECORD_MAX_BYTES, "configuration record exceeds the work buffer");
_Static_assert((SETTINGS_CAL_BASE_CHANNELS + SETTINGS_CAL_PD_CHANNELS) == SETTINGS_CAL_CHANNELS,
               "calibration channel counts do not add up");

/** Storage of the user configuration record. */
static nvm_store_t s_store =
{
  .address_a    = CFG_SETTINGS_ADDR_COPY_A,
  .address_b    = CFG_SETTINGS_ADDR_COPY_B,
  .area_size    = CFG_SETTINGS_AREA_SIZE,
  .magic        = RECORD_MAGIC,
  .version      = RECORD_VERSION,
  .payload_size = (uint16_t)sizeof(settings_t),
};
/** Copy used while loading and storing; static: too large for a task stack. */
static settings_t s_shadow;
/** Current settings. */
static settings_t s_settings;
/** true while the RAM copy differs from the EEPROM. */
static volatile bool s_dirty;
/** Time of the last change, for the save delay. */
static uint32_t s_dirty_since_ms;
/** true = write at the next settings_process() regardless of the delay. */
static volatile bool s_save_now;
/** Mutex protecting s_settings, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Take the settings mutex when the scheduler runs.
 * @param  None
 * @return None
 */
static void lock(void)
{
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  }
}

/**
 * @brief  Release the settings mutex when the scheduler runs.
 * @param  None
 * @return None
 */
static void unlock(void)
{
  if (xTaskGetSchedulerState() == taskSCHEDULER_RUNNING)
  {
    (void)xSemaphoreGive(s_mutex);
  }
}

/**
 * @brief  Fill a settings structure with the factory defaults of CONFIG.h.
 * @param  out  Receives the defaults.
 * @return None
 */
static void load_defaults(settings_t *out)
{
  static const uint8_t ip[4]   = CFG_NET_STATIC_IP_DEFAULT;
  static const uint8_t mask[4] = CFG_NET_STATIC_MASK_DEFAULT;
  static const uint8_t gw[4]   = CFG_NET_STATIC_GW_DEFAULT;
  static const uint8_t dns[4]  = CFG_NET_STATIC_DNS_DEFAULT;
  static const uint16_t profile[MPQ4242_PDO_COUNT][4] = CFG_PD_PROFILE_DEFAULT;

  (void)memset(out, 0, sizeof(*out));
  (void)strncpy(out->label, CFG_DEVICE_LABEL_DEFAULT, sizeof(out->label) - 1U);
  out->pd_enable_mask       = CFG_PD_ENABLE_DEFAULT_MASK;
  out->usba_enable_mask     = CFG_USBA_ENABLE_DEFAULT_MASK;
  out->can_node_id          = CFG_CAN_NODE_ID_DEFAULT;
  out->can_supply           = CFG_CAN_SUPPLY_DEFAULT;
  out->can_termination      = CFG_CAN_TERMINATION_DEFAULT;
  out->can_tx_fd            = CFG_CAN_TX_FD_DEFAULT;
  out->can_status_period_ms = CFG_CAN_STATUS_PERIOD_MS_DEFAULT;
  out->net_dhcp             = CFG_NET_DHCP_DEFAULT;
  (void)memcpy(out->net_ip, ip, sizeof(out->net_ip));
  (void)memcpy(out->net_mask, mask, sizeof(out->net_mask));
  (void)memcpy(out->net_gateway, gw, sizeof(out->net_gateway));
  (void)memcpy(out->net_dns, dns, sizeof(out->net_dns));
  (void)strncpy(out->hostname, CFG_NET_HOSTNAME_DEFAULT, sizeof(out->hostname) - 1U);
  (void)strncpy(out->snmp_community_ro, CFG_SNMP_COMMUNITY_RO_DEFAULT, sizeof(out->snmp_community_ro) - 1U);
  (void)strncpy(out->snmp_community_rw, CFG_SNMP_COMMUNITY_RW_DEFAULT, sizeof(out->snmp_community_rw) - 1U);
  for (size_t i = 0U; i < CFG_PD_PORT_MAX; i++)
  {
    (void)snprintf(out->pd_name[i], sizeof(out->pd_name[i]), "PD-Port%u", (unsigned)(i + 1U));
  }
  for (size_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
  {
    (void)snprintf(out->usba_name[i], sizeof(out->usba_name[i]), "USBA-Port%u", (unsigned)(i + 1U));
  }
  for (size_t i = 0U; i < SETTINGS_CAL_BASE_CHANNELS; i++)
  {
    out->cal[i].gain_ppm = 1000000;
    out->cal[i].offset = 0;
  }

  /* Layout version 2 */
  for (size_t i = 0U; i < CFG_PD_PORT_MAX; i++)
  {
    out->pd_startup[i] = CFG_PD_STARTUP_DEFAULT;
    out->pd_profile_mode[i] = CFG_PD_PROFILE_MODE_DEFAULT;
    for (uint8_t index = 1U; index <= MPQ4242_PDO_COUNT; index++)
    {
      mpq4242_pdo_t pdo;

      pdo.type = (uint8_t)profile[index - 1U][0];
      pdo.voltage_mv = profile[index - 1U][1];
      pdo.min_voltage_mv = profile[index - 1U][2];
      pdo.current_ma = profile[index - 1U][3];
      (void)mpq4242_pdo_encode(out->pd_profile[i], index, &pdo);
    }
  }
  for (size_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
  {
    out->usba_startup[i] = CFG_USBA_STARTUP_DEFAULT;
    out->usba_alert_enable[i] = CFG_USBA_ALERT_ENABLE_DEFAULT;
    out->usba_current_sample_time[i] = CFG_USBA_CURRENT_SAMPLE_TIME_DEFAULT;
    out->usba_current_averaging[i] = CFG_USBA_CURRENT_AVERAGING_DEFAULT;
    out->usba_current_range[i] = CFG_USBA_CURRENT_RANGE_DEFAULT;
    out->usba_voltage_sample_time[i] = CFG_USBA_VOLTAGE_SAMPLE_TIME_DEFAULT;
    out->usba_voltage_averaging[i] = CFG_USBA_VOLTAGE_AVERAGING_DEFAULT;
    out->usba_voltage_high_mv[i] = CFG_USBA_VOLTAGE_HIGH_DEFAULT_MV;
    out->usba_voltage_low_mv[i] = CFG_USBA_VOLTAGE_LOW_DEFAULT_MV;
    out->usba_current_high_ma[i] = CFG_USBA_CURRENT_HIGH_DEFAULT_MA;
    out->usba_current_low_ma[i] = CFG_USBA_CURRENT_LOW_DEFAULT_MA;
  }
  out->can_nominal_bitrate = CFG_CAN_NOMINAL_BITRATE_DEFAULT;
  out->can_data_bitrate = CFG_CAN_DATA_BITRATE_DEFAULT;
  out->net_mdns = CFG_NET_MDNS_DEFAULT;
  out->snmp_enable = CFG_SNMP_ENABLE_DEFAULT;
  out->metrics_enable = CFG_METRICS_ENABLE_DEFAULT;
  out->can_tx_brs = CFG_CAN_TX_BRS_DEFAULT;

  /* Layout version 3 */
  for (size_t i = 0U; i < CFG_PD_PORT_MAX; i++)
  {
    out->pd_fault_recovery[i] = CFG_FAULT_RECOVERY_DEFAULT;
    out->pd_fault_retry_limit[i] = CFG_FAULT_RETRY_LIMIT_DEFAULT;
    out->pd_fault_retry_delay_s[i] = CFG_FAULT_RETRY_DELAY_DEFAULT_S;
    out->pd_protection_mode[i] = CFG_PD_PROTECTION_MODE_DEFAULT;
    for (uint8_t field = 0U; field < MPQ4242_PROTECTION_COUNT; field++)
    {
      out->pd_protection[i][field] = mpq4242_protection_default(field);
    }
  }
  for (size_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
  {
    out->usba_fault_recovery[i] = CFG_FAULT_RECOVERY_DEFAULT;
    out->usba_fault_retry_limit[i] = CFG_FAULT_RETRY_LIMIT_DEFAULT;
    out->usba_fault_retry_delay_s[i] = CFG_FAULT_RETRY_DELAY_DEFAULT_S;
  }

  /* Layout version 4: one library profile, "Default", with the default
     profile; a library profile without a name is not in use. The ports use
     their own table. */
  (void)strncpy(out->pd_library_name[0], CFG_PD_LIBRARY_DEFAULT_NAME, SETTINGS_NAME_MAX - 1U);
  for (size_t i = 0U; i < CFG_PD_LIBRARY_COUNT; i++)
  {
    (void)memcpy(out->pd_library[i], out->pd_profile[0], SETTINGS_PD_PROFILE_BYTES);
  }

  /* Layout version 5 */
  for (size_t i = 0U; i < SETTINGS_CAL_PD_CHANNELS; i++)
  {
    out->cal_pd[i].gain_ppm = 1000000;
    out->cal_pd[i].offset = 0;
  }
}

/**
 * @brief  Create the settings mutex and load the defaults. Call once before
 *         the scheduler starts.
 * @param  None
 * @return None
 */
void settings_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
  load_defaults(&s_settings);
}

/**
 * @brief  Replace a port name that is still the default of an earlier
 *         firmware by the present default. A name the user chose is kept.
 * @param  name        Port name of SETTINGS_NAME_MAX bytes, terminated.
 * @param  old_format  Format of the earlier default, with the port number.
 * @param  new_format  Format of the present default, with the port number.
 * @param  index       Port index.
 * @return None
 */
static void rename_legacy(char *name, const char *old_format, const char *new_format, size_t index)
{
  char legacy[SETTINGS_NAME_MAX];

  (void)snprintf(legacy, sizeof(legacy), old_format, (unsigned)(index + 1U));
  if (strcmp(name, legacy) == 0)
  {
    (void)snprintf(name, SETTINGS_NAME_MAX, new_format, (unsigned)(index + 1U));
  }
}

/**
 * @brief  Replace values that are still the defaults of an earlier firmware
 *         by the present defaults; values the user chose are kept.
 *         USB-A warning limits: the power-on limits of the PAC1720 (39843 mV,
 *         0 mV, 3970 mA, -4002 mA) become the limits of a USB 2.0 port.
 *         Profile library: "Profile 1" becomes the default profile, the
 *         unnamed profiles "Profile 2".."Profile 4" that no port follows are
 *         removed. A port that follows a profile without a name uses its own
 *         table.
 * @param  settings  Loaded configuration; changed in place.
 * @return None
 */
static void update_earlier_defaults(settings_t *settings)
{
  char legacy[SETTINGS_NAME_MAX];

  for (size_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
  {
    if ((settings->usba_voltage_high_mv[i] == 39843U) && (settings->usba_voltage_low_mv[i] == 0U) &&
        (settings->usba_current_high_ma[i] == 3970) && (settings->usba_current_low_ma[i] == -4002))
    {
      settings->usba_voltage_high_mv[i] = CFG_USBA_VOLTAGE_HIGH_DEFAULT_MV;
      settings->usba_voltage_low_mv[i] = CFG_USBA_VOLTAGE_LOW_DEFAULT_MV;
      settings->usba_current_high_ma[i] = CFG_USBA_CURRENT_HIGH_DEFAULT_MA;
      settings->usba_current_low_ma[i] = CFG_USBA_CURRENT_LOW_DEFAULT_MA;
    }
  }
  for (size_t i = 0U; i < CFG_PD_LIBRARY_COUNT; i++)
  {
    bool followed = false;

    (void)snprintf(legacy, sizeof(legacy), "Profile %u", (unsigned)(i + 1U));
    for (size_t port = 0U; port < CFG_PD_PORT_MAX; port++)
    {
      followed = followed || (settings->pd_profile_source[port] == (uint8_t)(i + 1U));
    }
    if ((strcmp(settings->pd_library_name[i], legacy) == 0) && ((i == 0U) || !followed))
    {
      (void)snprintf(settings->pd_library_name[i], SETTINGS_NAME_MAX, "%s",
                     (i == 0U) ? CFG_PD_LIBRARY_DEFAULT_NAME : "");
    }
  }
  for (size_t port = 0U; port < CFG_PD_PORT_MAX; port++)
  {
    uint8_t source = settings->pd_profile_source[port];

    if ((source > CFG_PD_LIBRARY_COUNT) ||
        ((source != 0U) && (settings->pd_library_name[source - 1U][0] == '\0')))
    {
      settings->pd_profile_source[port] = 0U;
    }
  }
}

/**
 * @brief  Load the configuration from the EEPROM. Needs the I2C bus, so it is
 *         called from a task.
 * @param  None
 * @return true when a valid record was found; false when the defaults stay
 *         in effect.
 */
bool settings_load(void)
{
  bool loaded;

  if (!nvm_store_check_map())
  {
    syslog_write(SYSLOG_WARNING, "EEPROM memory map header missing or of another version");
  }

  /* Members a shorter, older record does not contain keep their defaults. */
  load_defaults(&s_shadow);
  loaded = nvm_store_load(&s_store, &s_shadow);
  if (loaded)
  {
    /* Strings from storage are terminated defensively. */
    s_shadow.label[sizeof(s_shadow.label) - 1U] = '\0';
    s_shadow.hostname[sizeof(s_shadow.hostname) - 1U] = '\0';
    s_shadow.snmp_community_ro[sizeof(s_shadow.snmp_community_ro) - 1U] = '\0';
    s_shadow.snmp_community_rw[sizeof(s_shadow.snmp_community_rw) - 1U] = '\0';
    for (size_t i = 0U; i < CFG_PD_PORT_MAX; i++)
    {
      s_shadow.pd_name[i][SETTINGS_NAME_MAX - 1U] = '\0';
      rename_legacy(s_shadow.pd_name[i], "USB-C %u", "PD-Port%u", i);
    }
    for (size_t i = 0U; i < CFG_USBA_PORT_COUNT; i++)
    {
      s_shadow.usba_name[i][SETTINGS_NAME_MAX - 1U] = '\0';
      rename_legacy(s_shadow.usba_name[i], "USB-A %u", "USBA-Port%u", i);
    }
    for (size_t i = 0U; i < CFG_PD_LIBRARY_COUNT; i++)
    {
      s_shadow.pd_library_name[i][SETTINGS_NAME_MAX - 1U] = '\0';
    }
    update_earlier_defaults(&s_shadow);
    lock();
    s_settings = s_shadow;
    unlock();
    syslog_write(SYSLOG_INFO, "configuration loaded (copy %c, seq %lu)", s_store.newest_is_a ? 'A' : 'B',
                 (unsigned long)s_store.sequence);
  }
  else
  {
    syslog_write(SYSLOG_WARNING, "no valid configuration in EEPROM, using defaults");
  }
  return loaded;
}

/**
 * @brief  Copy the current configuration.
 * @param  out  Receives the configuration.
 * @return None
 */
void settings_get(settings_t *out)
{
  if (out != NULL)
  {
    lock();
    *out = s_settings;
    unlock();
  }
}

/**
 * @brief  Replace the configuration. It is written to the EEPROM by
 *         settings_process() when it differs from the stored one.
 * @param  in  New configuration.
 * @return None
 */
void settings_set(const settings_t *in)
{
  if (in == NULL)
  {
    return;
  }
  lock();
  if (memcmp(&s_settings, in, sizeof(s_settings)) != 0)
  {
    s_settings = *in;
    s_dirty_since_ms = bsp_millis();
    s_dirty = true;
  }
  unlock();
}

/**
 * @brief  Take the settings mutex and give read access to the configuration
 *         without copying it. Every call must be followed by
 *         settings_unlock(false). The caller must not block while it holds
 *         the configuration.
 * @param  None
 * @return The configuration; valid until settings_unlock().
 */
const settings_t *settings_lock(void)
{
  lock();
  return &s_settings;
}

/**
 * @brief  Take the settings mutex and give write access to the configuration
 *         without copying it. Every call must be followed by
 *         settings_unlock(); pass true when a member was changed. The caller
 *         must not block while it holds the configuration.
 * @param  None
 * @return The configuration; valid until settings_unlock().
 */
settings_t *settings_edit(void)
{
  lock();
  return &s_settings;
}

/**
 * @brief  Release the configuration taken with settings_lock() or
 *         settings_edit().
 * @param  changed  true = the configuration was modified; it is then written
 *                  to the EEPROM by settings_process() after the save delay.
 * @return None
 */
void settings_unlock(bool changed)
{
  if (changed)
  {
    s_dirty_since_ms = bsp_millis();
    s_dirty = true;
  }
  unlock();
}

/**
 * @brief  Request an immediate write at the next settings_process() call.
 * @param  None
 * @return None
 */
void settings_save_now(void)
{
  s_dirty = true;
  s_save_now = true;
}

/**
 * @brief  Restore the defaults of CONFIG.h and request a write. Factory
 *         information, factory calibration and the stored password are kept
 *         in records of their own and are not touched.
 * @param  None
 * @return None
 */
void settings_factory_reset(void)
{
  lock();
  load_defaults(&s_settings);
  unlock();
  settings_save_now();
  syslog_write(SYSLOG_WARNING, "configuration reset to factory defaults");
}

/**
 * @brief  Write pending changes to the EEPROM. Called periodically from the
 *         power task.
 * @param  None
 * @return None
 */
void settings_process(void)
{
  if (!s_dirty)
  {
    return;
  }
  if (!s_save_now && ((bsp_millis() - s_dirty_since_ms) < CFG_SETTINGS_SAVE_DELAY_MS))
  {
    return;
  }
  s_dirty = false;
  s_save_now = false;

  lock();
  s_shadow = s_settings;
  unlock();
  bool ok = nvm_store_save(&s_store, &s_shadow);
  if (!ok)
  {
    health_set_detail(HEALTH_SETTINGS, "settings could not be written to the EEPROM");
  }
  health_set(HEALTH_SETTINGS, !ok);
  if (ok)
  {
    syslog_write(SYSLOG_INFO, "configuration stored (seq %lu)", (unsigned long)s_store.sequence);
  }
  else
  {
    syslog_write(SYSLOG_ERROR, "configuration could not be stored");
  }
}

/**
 * @brief  State of the configuration in RAM.
 * @param  None
 * @return true while changes wait to be written to the EEPROM.
 */
bool settings_pending(void)
{
  return s_dirty;
}
