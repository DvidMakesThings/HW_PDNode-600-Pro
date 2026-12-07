/**
 * @file    calibration.c
 * @brief   Calibration of the measurement channels.
 */

#include "calibration.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "nvm_store.h"
#include "settings.h"
#include "syslog.h"
#include "FreeRTOS.h"
#include "task.h"

#define RECORD_MAGIC    0x4C41434EUL  /**< "NCAL", marks the factory calibration record. */
#define RECORD_VERSION  2U            /**< Layout version of the record; version 1 had the first 8 channels. */
#define GAIN_UNITY      1000000       /**< Gain 1.0 in ppm. */

_Static_assert((size_t)CAL_CHANNEL_COUNT == SETTINGS_CAL_CHANNELS, "calibration channels and settings do not match");
_Static_assert((size_t)CAL_PD1_VOLTAGE == SETTINGS_CAL_BASE_CHANNELS, "PD channels must follow the stored cal[] block");

/** Factory calibration record as stored in the EEPROM. */
typedef struct
{
  settings_cal_t cal[CAL_CHANNEL_COUNT];  /**< Coefficients of all channels. */
} cal_record_t;

/** Name and unit of the channels, indexed by ::cal_channel_t. */
static const struct
{
  const char *name;
  const char *unit;
} s_channels[CAL_CHANNEL_COUNT] =
{
  [CAL_VIN]           = { "input voltage",       "mV" },
  [CAL_INPUT_CURRENT] = { "input current",       "mA" },
  [CAL_CAN_CURRENT]   = { "CAN supply current",  "mA" },
  [CAL_MGMT_VBUS]     = { "management USB VBUS", "mV" },
  [CAL_USBA1_VOLTAGE] = { "USB-A 1 voltage",     "mV" },
  [CAL_USBA1_CURRENT] = { "USB-A 1 current",     "mA" },
  [CAL_USBA2_VOLTAGE] = { "USB-A 2 voltage",     "mV" },
  [CAL_USBA2_CURRENT] = { "USB-A 2 current",     "mA" },
  [CAL_PD1_VOLTAGE]   = { "PD-Port1 voltage",    "mV" },
  [CAL_PD2_VOLTAGE]   = { "PD-Port2 voltage",    "mV" },
  [CAL_PD3_VOLTAGE]   = { "PD-Port3 voltage",    "mV" },
  [CAL_PD4_VOLTAGE]   = { "PD-Port4 voltage",    "mV" },
};

/** Storage of the factory calibration record. */
static nvm_store_t s_store =
{
  .address_a    = CFG_NVM_ADDR_FACTORY_CAL_A,
  .address_b    = CFG_NVM_ADDR_FACTORY_CAL_B,
  .area_size    = CFG_NVM_SMALL_AREA_SIZE,
  .magic        = RECORD_MAGIC,
  .version      = RECORD_VERSION,
  .payload_size = (uint16_t)sizeof(cal_record_t),
};
/** Active coefficients; gain 1 until calibration_start() ran. */
static settings_cal_t s_active[CAL_CHANNEL_COUNT];
/** Factory calibration; valid while s_factory_present is set. */
static cal_record_t s_factory;
static bool s_factory_present;
/** Last reading of every channel. */
static int32_t s_raw[CAL_CHANNEL_COUNT];
static int32_t s_value[CAL_CHANNEL_COUNT];
/** false until the active coefficients were taken from the configuration. */
static bool s_started;

/**
 * @brief  Check a pair of coefficients against the limits of CONFIG.h.
 * @param  cal  Coefficients.
 * @return true when both are inside their limits.
 */
static bool coefficients_ok(const settings_cal_t *cal)
{
  return (cal->gain_ppm >= (int32_t)CFG_CAL_GAIN_MIN_PPM) && (cal->gain_ppm <= (int32_t)CFG_CAL_GAIN_MAX_PPM) &&
         (cal->offset >= -(int32_t)CFG_CAL_OFFSET_MAX) && (cal->offset <= (int32_t)CFG_CAL_OFFSET_MAX);
}

/**
 * @brief  Make a set of coefficients the active one, in RAM and in the user
 *         configuration.
 * @param  cal  Coefficients of all channels.
 * @return None
 */
static void activate(const settings_cal_t cal[CAL_CHANNEL_COUNT])
{
  settings_t *settings;

  taskENTER_CRITICAL();
  (void)memcpy(s_active, cal, sizeof(s_active));
  taskEXIT_CRITICAL();

  settings = settings_edit();
  (void)memcpy(settings->cal, cal, sizeof(settings->cal));
  (void)memcpy(settings->cal_pd, &cal[SETTINGS_CAL_BASE_CHANNELS], sizeof(settings->cal_pd));
  settings_unlock(true);
}

/**
 * @brief  Take the active coefficients from the loaded configuration and
 *         load the factory calibration record. Called from a task after
 *         settings_load().
 * @param  None
 * @return None
 */
void calibration_start(void)
{
  settings_cal_t cal[CAL_CHANNEL_COUNT];
  const settings_t *settings;
  cal_record_t record;

  settings = settings_lock();
  (void)memcpy(cal, settings->cal, sizeof(settings->cal));
  (void)memcpy(&cal[SETTINGS_CAL_BASE_CHANNELS], settings->cal_pd, sizeof(settings->cal_pd));
  settings_unlock(false);
  for (size_t i = 0U; i < (size_t)CAL_CHANNEL_COUNT; i++)
  {
    /* Coefficients outside the limits (damaged or foreign data) are not
       used. */
    if (!coefficients_ok(&cal[i]))
    {
      cal[i].gain_ppm = GAIN_UNITY;
      cal[i].offset = 0;
    }
  }
  taskENTER_CRITICAL();
  (void)memcpy(s_active, cal, sizeof(s_active));
  s_started = true;
  taskEXIT_CRITICAL();

  /* A record of version 1 holds the first channels only; the others keep
     gain 1 and offset 0. */
  for (size_t i = 0U; i < (size_t)CAL_CHANNEL_COUNT; i++)
  {
    record.cal[i].gain_ppm = GAIN_UNITY;
    record.cal[i].offset = 0;
  }
  s_factory_present = nvm_store_load(&s_store, &record);
  if (s_factory_present)
  {
    for (size_t i = 0U; i < (size_t)CAL_CHANNEL_COUNT; i++)
    {
      s_factory_present = s_factory_present && coefficients_ok(&record.cal[i]);
    }
  }
  if (s_factory_present)
  {
    s_factory = record;
  }
  else
  {
    syslog_write(SYSLOG_INFO, "CAL: no factory calibration stored");
  }
}

/**
 * @brief  Calibrate a reading and remember it for calibration_get().
 * @param  channel  Channel.
 * @param  raw      Reading before calibration.
 * @return Calibrated reading.
 */
int32_t calibration_apply(cal_channel_t channel, int32_t raw)
{
  settings_cal_t cal = { GAIN_UNITY, 0 };
  int32_t value;

  if ((size_t)channel >= (size_t)CAL_CHANNEL_COUNT)
  {
    return raw;
  }
  taskENTER_CRITICAL();
  if (s_started)
  {
    cal = s_active[channel];
  }
  taskEXIT_CRITICAL();

  value = (int32_t)(((int64_t)raw * (int64_t)cal.gain_ppm) / (int64_t)GAIN_UNITY) + cal.offset;

  taskENTER_CRITICAL();
  s_raw[channel] = raw;
  s_value[channel] = value;
  taskEXIT_CRITICAL();
  return value;
}

/**
 * @brief  Read the state of a channel.
 * @param  channel  Channel.
 * @param  out      Receives the state.
 * @return true when the channel exists.
 */
bool calibration_get(cal_channel_t channel, cal_info_t *out)
{
  if (((size_t)channel >= (size_t)CAL_CHANNEL_COUNT) || (out == NULL))
  {
    return false;
  }
  out->name = s_channels[channel].name;
  out->unit = s_channels[channel].unit;
  taskENTER_CRITICAL();
  out->raw = s_raw[channel];
  out->value = s_value[channel];
  out->gain_ppm = s_started ? s_active[channel].gain_ppm : GAIN_UNITY;
  out->offset = s_started ? s_active[channel].offset : 0;
  taskEXIT_CRITICAL();
  return true;
}

/**
 * @brief  Change the active coefficients of a channel. They take effect with
 *         the next reading and are stored with the user configuration.
 * @param  channel   Channel.
 * @param  gain_ppm  Gain, CFG_CAL_GAIN_MIN_PPM..CFG_CAL_GAIN_MAX_PPM.
 * @param  offset    Offset, -CFG_CAL_OFFSET_MAX..CFG_CAL_OFFSET_MAX.
 * @return true when the values were accepted.
 */
bool calibration_set(cal_channel_t channel, int32_t gain_ppm, int32_t offset)
{
  settings_cal_t cal[CAL_CHANNEL_COUNT];

  if ((size_t)channel >= (size_t)CAL_CHANNEL_COUNT)
  {
    return false;
  }
  taskENTER_CRITICAL();
  (void)memcpy(cal, s_active, sizeof(cal));
  taskEXIT_CRITICAL();

  cal[channel].gain_ppm = gain_ppm;
  cal[channel].offset = offset;
  if (!coefficients_ok(&cal[channel]))
  {
    return false;
  }
  activate(cal);
  return true;
}

/**
 * @brief  Replace the active coefficients by the factory calibration, or by
 *         gain 1 and offset 0 when the device has no factory calibration.
 * @param  None
 * @return None
 */
void calibration_restore_factory(void)
{
  settings_cal_t cal[CAL_CHANNEL_COUNT];

  for (size_t i = 0U; i < (size_t)CAL_CHANNEL_COUNT; i++)
  {
    if (s_factory_present)
    {
      cal[i] = s_factory.cal[i];
    }
    else
    {
      cal[i].gain_ppm = GAIN_UNITY;
      cal[i].offset = 0;
    }
  }
  activate(cal);
  syslog_write(SYSLOG_WARNING, "CAL: %s", s_factory_present ? "factory calibration restored"
                                                             : "no factory calibration, coefficients set to neutral");
}

/**
 * @brief  Store the active coefficients as the factory calibration.
 * @param  None
 * @return true when the record was written.
 */
bool calibration_store_factory(void)
{
  cal_record_t record;
  bool ok;

  taskENTER_CRITICAL();
  (void)memcpy(record.cal, s_active, sizeof(record.cal));
  taskEXIT_CRITICAL();

  ok = nvm_store_save(&s_store, &record);
  if (ok)
  {
    s_factory = record;
    s_factory_present = true;
  }
  syslog_write(ok ? SYSLOG_WARNING : SYSLOG_ERROR, "CAL: factory calibration %s", ok ? "stored" : "could not be stored");
  return ok;
}

/**
 * @brief  Existence of a factory calibration record.
 * @param  None
 * @return true when the EEPROM holds a factory calibration.
 */
bool calibration_factory_present(void)
{
  return s_factory_present;
}
