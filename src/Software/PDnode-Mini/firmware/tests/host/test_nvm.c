/**
 * @file    test_nvm.c
 * @brief   PC-side test of the EEPROM record store and of the services that
 *          keep data in it: configuration, calibration, factory information
 *          and password protection.
 *
 * The firmware sources settings.c, nvm_store.c, calibration.c, identity.c,
 * auth.c and sha256.c are linked unchanged. This file replaces the EEPROM
 * driver by an array in RAM and the board support functions by stand-ins
 * with a clock that the test sets.
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>". The exit code
 * is the number of failed checks.
 */

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

#include "CONFIG.h"
#include "mpq4242.h"
#include "settings.h"
#include "nvm_store.h"
#include "calibration.h"
#include "identity.h"
#include "auth.h"
#include "at24c256.h"
#include "bsp_system.h"
#include "syslog.h"
#include "health.h"

/** Content of the simulated EEPROM. */
static uint8_t g_ee[CFG_EEPROM_SIZE_BYTES];
/** Number of at24c256_write() calls. */
static int g_writes;
/** When not negative: the next EEPROM write stores this number of bytes only and fails. */
static int g_fail_after = -1;
/** Not 0: bsp_random() fails. */
static int g_random_fail;
/** Value returned by bsp_millis(). */
static uint32_t g_now;
/** Value returned by bsp_uptime_s(). */
static uint32_t g_uptime;
/** Health flags set through health_set(). */
static uint32_t g_health;
/** State of the pseudo random generator behind bsp_random(). */
static uint32_t g_rand = 12345;

/**
 * @brief  Stand-in for the EEPROM driver: read from the simulated EEPROM.
 * @param  a  First byte to read.
 * @param  d  Receives the data.
 * @param  n  Number of bytes.
 * @return true on success, false when the range ends behind the EEPROM.
 */
bool at24c256_read(uint16_t a, uint8_t *d, size_t n)
{
  if ((size_t)a + n > sizeof g_ee)
  {
    return false;
  }
  memcpy(d, &g_ee[a], n);
  return true;
}

/**
 * @brief  Stand-in for the EEPROM driver: write to the simulated EEPROM and
 *         count the call. While g_fail_after is not negative, the call stores
 *         the first g_fail_after bytes only, reports a failure and sets
 *         g_fail_after back to -1; this simulates an interrupted write.
 * @param  a  First byte to write.
 * @param  d  Data to write.
 * @param  n  Number of bytes.
 * @return true on success, false when the range ends behind the EEPROM or the
 *         write was interrupted.
 */
bool at24c256_write(uint16_t a, const uint8_t *d, size_t n)
{
  g_writes++;
  if ((size_t)a + n > sizeof g_ee)
  {
    return false;
  }
  if (g_fail_after >= 0)
  {
    size_t part = (size_t)g_fail_after < n ? (size_t)g_fail_after : n;
    memcpy(&g_ee[a], d, part);
    g_fail_after = -1;
    return false;
  }
  memcpy(&g_ee[a], d, n);
  return true;
}

/**
 * @brief  Stand-in for the MCU CRC unit: CRC-32/MPEG-2 (polynomial 0x04C11DB7,
 *         initial value 0xFFFFFFFF, no bit reversal, no final XOR).
 * @param  data  Data to process.
 * @param  n     Number of bytes.
 * @return CRC value.
 */
uint32_t bsp_crc32(const void *data, size_t n)
{
  const uint8_t *p = data;
  uint32_t c = 0xFFFFFFFFu;
  while (n--)
  {
    c ^= (uint32_t)*p++ << 24;
    for (int i = 0; i < 8; i++)
    {
      c = (c & 0x80000000u) ? (c << 1) ^ 0x04C11DB7u : c << 1;
    }
  }
  return c;
}

/**
 * @brief  Stand-in for the millisecond counter; the test sets the time.
 * @param  None
 * @return g_now.
 */
uint32_t bsp_millis(void)
{
  return g_now;
}

/**
 * @brief  Stand-in for the uptime counter; the test sets the time.
 * @param  None
 * @return g_uptime.
 */
uint32_t bsp_uptime_s(void)
{
  return g_uptime;
}

/**
 * @brief  Stand-in for the random number generator: a linear congruential
 *         generator, so that every run uses the same numbers. Fails while
 *         g_random_fail is set.
 * @param  o  Receives the bytes.
 * @param  n  Number of bytes.
 * @return true when the buffer was filled.
 */
bool bsp_random(void *o, size_t n)
{
  uint8_t *p = o;
  if (g_random_fail)
  {
    return false;
  }
  while (n--)
  {
    g_rand = g_rand * 1103515245u + 12345u;
    *p++ = (uint8_t)(g_rand >> 16);
  }
  return true;
}

/**
 * @brief  Stand-in for the unique device identifier of the MCU: a fixed value.
 * @param  u  Receives the three identifier words.
 * @return None
 */
void bsp_unique_id(uint32_t u[3])
{
  u[0] = 0x11111111;
  u[1] = 0x22222222;
  u[2] = 0x33333333;
}

/**
 * @brief  Stand-in for the event log: the message is discarded.
 * @param  l  Severity.
 * @param  f  printf format string, followed by its arguments.
 * @return None
 */
void syslog_write(syslog_level_t l, const char *f, ...)
{
}

/**
 * @brief  Stand-in for the health service: keep the flag in g_health.
 * @param  f  Flag.
 * @param  a  true sets the flag, false clears it.
 * @return None
 */
void health_set(health_flag_t f, bool a)
{
  if (a)
  {
    g_health |= f;
  }
  else
  {
    g_health &= ~(uint32_t)f;
  }
}

/**
 * @brief  Stand-in for the health service: the cause text is discarded.
 * @param  f  Flag.
 * @param  t  Cause text.
 * @return None
 */
void health_set_detail(health_flag_t f, const char *t)
{
}

/** Number of failed checks. */
static int fails;

/** Evaluate the condition c once, print "PASS <n>" or "FAIL <n>" and count a failure. */
#define CHECK(n, c)                              \
  do                                             \
  {                                              \
    int ok_ = (c) ? 1 : 0;                       \
    printf("%s %s\n", ok_ ? "PASS" : "FAIL", n); \
    if (!ok_)                                    \
    {                                            \
      fails++;                                   \
    }                                            \
  } while (0)

/**
 * @brief  Simulate a restart of the device: the configuration in RAM is
 *         initialised again and the configuration, factory information,
 *         factory calibration and password records are read from the EEPROM.
 * @param  None
 * @return Result of settings_load(): true when a valid configuration record
 *         was found.
 */
static bool reboot(void)
{
  bool ok;
  settings_init();
  ok = settings_load();
  identity_load();
  calibration_start();
  auth_load();
  return ok;
}

/**
 * @brief  Let the save delay of the configuration pass and run the periodic
 *         settings_process() call that writes pending changes.
 * @param  None
 * @return None
 */
static void save(void)
{
  g_now += CFG_SETTINGS_SAVE_DELAY_MS + 1;
  settings_process();
}

/**
 * @brief  Search the simulated EEPROM for a text.
 * @param  needle  Text to look for, without its terminating zero.
 * @return 1 when the text is stored anywhere in the EEPROM, otherwise 0.
 */
static int contains(const char *needle)
{
  size_t n = strlen(needle);
  for (size_t i = 0; i + n <= sizeof g_ee; i++)
  {
    if (memcmp(&g_ee[i], needle, n) == 0)
    {
      return 1;
    }
  }
  return 0;
}

/**
 * @brief  Check that a range of the simulated EEPROM is erased.
 * @param  a  First address of the range.
 * @param  b  Last address of the range.
 * @return 1 when every byte of the range is 0xFF, otherwise 0.
 */
static int region_blank(size_t a, size_t b)
{
  for (size_t i = a; i <= b; i++)
  {
    if (g_ee[i] != 0xFF)
    {
      return 0;
    }
  }
  return 1;
}

/**
 * @brief  Run the checks on an EEPROM that starts blank: configuration
 *         defaults, delayed and alternating writes, damaged and interrupted
 *         records, a record of an older layout, calibration, factory
 *         information, factory reset, password, sessions and the EEPROM areas
 *         that must stay unused.
 * @param  None
 * @return Number of failed checks.
 */
int main(void)
{
  settings_t s;
  cal_info_t ci;
  char text[64];
  char serial[IDENTITY_SERIAL_MAX];
  uint8_t mac[6];
  uint8_t mac2[6];
  char token[AUTH_TOKEN_CHARS + 1];
  char token2[AUTH_TOKEN_CHARS + 1];
  uint8_t hash1[32];
  int w;

  memset(g_ee, 0xFF, sizeof g_ee);
  nvm_store_init();
  auth_init();

  /* Configuration: defaults, write only after a change and after the save delay. */
  CHECK("blank EEPROM: defaults in effect", !reboot());
  settings_get(&s);
  CHECK("defaults: USB-A off, CAN termination on, port names",
        s.usba_enable_mask == 0 && s.can_termination == 1 && strcmp(s.pd_name[2], "PD-Port3") == 0 &&
        strcmp(s.usba_name[1], "USBA-Port2") == 0 && s.cal[0].gain_ppm == 1000000);
  CHECK("memory map header written",
        g_ee[0] == 'P' && g_ee[1] == 'D' && g_ee[2] == 'N' && g_ee[3] == 'E' && g_ee[4] == CFG_NVM_MAP_VERSION);
  w = g_writes;
  settings_set(&s);
  save();
  settings_process();
  CHECK("no EEPROM write without a change", g_writes == w && !settings_pending());

  strcpy(s.label, "Rack 3");
  strcpy(s.pd_name[2], "Camera");
  s.usba_enable_mask = 2;
  settings_set(&s);
  CHECK("change is pending, not yet written", settings_pending() && g_writes == w);
  settings_process();
  CHECK("write waits for the save delay", g_writes == w);
  save();
  CHECK("one write to copy A",
        g_writes == w + 1 && g_ee[CFG_SETTINGS_ADDR_COPY_A] == 'P' && g_ee[CFG_SETTINGS_ADDR_COPY_B] == 0xFF);
  CHECK("restart: configuration loaded", reboot());
  settings_get(&s);
  CHECK("values kept",
        strcmp(s.label, "Rack 3") == 0 && strcmp(s.pd_name[2], "Camera") == 0 && s.usba_enable_mask == 2);

  /* Two copies: the newest valid one is used. */
  strcpy(s.label, "Rack 4");
  settings_set(&s);
  save();
  CHECK("second write goes to copy B", g_ee[CFG_SETTINGS_ADDR_COPY_B] == 'P');
  reboot();
  settings_get(&s);
  CHECK("newest copy wins", strcmp(s.label, "Rack 4") == 0);
  g_ee[CFG_SETTINGS_ADDR_COPY_B + 20] ^= 0x10;
  reboot();
  settings_get(&s);
  CHECK("damaged newest copy: previous configuration used",
        strcmp(s.label, "Rack 3") == 0 && strcmp(s.pd_name[2], "Camera") == 0);

  /* A write that is interrupted after 100 bytes. */
  strcpy(s.label, "Rack 5");
  settings_set(&s);
  g_fail_after = 100;
  save();
  CHECK("interrupted write reported", (g_health & HEALTH_SETTINGS) != 0);
  CHECK("restart after interrupted write: last good configuration",
        reboot() && (settings_get(&s), strcmp(s.label, "Rack 3") == 0));
  strcpy(s.label, "Rack 6");
  settings_set(&s);
  save();
  reboot();
  settings_get(&s);
  CHECK("next write succeeds", strcmp(s.label, "Rack 6") == 0 && (g_health & HEALTH_SETTINGS) == 0);

  {
    /* Record written by an older firmware: shorter payload. */
    static settings_t old;
    nvm_store_t st = { CFG_SETTINGS_ADDR_COPY_A, CFG_SETTINGS_ADDR_COPY_B, CFG_SETTINGS_AREA_SIZE, 0x4D4E4450UL, 1,
                       140 };

    memset(g_ee + CFG_SETTINGS_ADDR_COPY_A, 0xFF, 2 * CFG_SETTINGS_AREA_SIZE);
    memset(&old, 0, sizeof old);
    strcpy(old.label, "Old firmware");
    old.can_node_id = 9;
    old.pd_enable_mask = 5;
    CHECK("older, shorter record written", nvm_store_save(&st, &old));
    reboot();
    settings_get(&s);
    CHECK("older record loads, new members get defaults",
          strcmp(s.label, "Old firmware") == 0 && s.can_node_id == 9 && strcmp(s.pd_name[0], "PD-Port1") == 0 &&
          s.cal[3].gain_ppm == 1000000);
    {
      mpq4242_pdo_t pdo;

      CHECK("older record: power profile is the factory 45 W profile, not in use",
            s.pd_profile_mode[0] == 0 && s.pd_startup[3] == CFG_PD_STARTUP_DEFAULT &&
            mpq4242_pdo_decode(s.pd_profile[3], 4, &pdo) && pdo.type == MPQ4242_PDO_FIXED &&
            pdo.voltage_mv == 20000 && pdo.current_ma == 2240 &&
            mpq4242_pdo_decode(s.pd_profile[3], 5, &pdo) && pdo.type == MPQ4242_PDO_OFF &&
            mpq4242_pdo_image_max_power_mw(s.pd_profile[0]) <= 45000);
      CHECK("older record: monitor, CAN and service defaults",
            s.usba_current_range[1] == 3 && s.usba_voltage_high_mv[0] == 5500 && s.usba_voltage_low_mv[1] == 4500 &&
            s.usba_current_high_ma[0] == 700 && s.usba_current_low_ma[1] == 0 &&
            s.usba_alert_enable[0] == 3 && s.can_nominal_bitrate == 0 && s.can_data_bitrate == 0 &&
            s.can_tx_brs == 1 && s.snmp_enable == 1 && s.metrics_enable == 1 && s.net_mdns == 1);
    }
  }

  {
    /* Record of layout version 3: port names that are still the earlier
       defaults get the present defaults, the profile library its defaults. */
    static settings_t old;
    nvm_store_t st = { CFG_SETTINGS_ADDR_COPY_A, CFG_SETTINGS_ADDR_COPY_B, CFG_SETTINGS_AREA_SIZE, 0x4D4E4450UL, 3,
                       (uint16_t)offsetof(settings_t, pd_library_name) };

    memset(g_ee + CFG_SETTINGS_ADDR_COPY_A, 0xFF, 2 * CFG_SETTINGS_AREA_SIZE);
    settings_get(&old);
    strcpy(old.pd_name[0], "USB-C 1");
    strcpy(old.pd_name[1], "Camera");
    strcpy(old.pd_name[2], "USB-C 1");
    strcpy(old.usba_name[1], "USB-A 2");
    old.usba_voltage_high_mv[0] = 39843;
    old.usba_voltage_low_mv[0] = 0;
    old.usba_current_high_ma[0] = 3970;
    old.usba_current_low_ma[0] = -4002;
    old.usba_voltage_high_mv[1] = 39843;
    old.usba_voltage_low_mv[1] = 0;
    old.usba_current_high_ma[1] = 1500;
    old.usba_current_low_ma[1] = -4002;
    CHECK("version 3 record written", nvm_store_save(&st, &old));
    reboot();
    settings_get(&s);
    CHECK("version 3: earlier default names renamed, own names and other numbers kept",
          strcmp(s.pd_name[0], "PD-Port1") == 0 && strcmp(s.pd_name[1], "Camera") == 0 &&
          strcmp(s.pd_name[2], "USB-C 1") == 0 && strcmp(s.usba_name[1], "USBA-Port2") == 0);
    CHECK("version 3: earlier default USB-A limits replaced, changed limits kept",
          s.usba_voltage_high_mv[0] == 5500 && s.usba_voltage_low_mv[0] == 4500 && s.usba_current_high_ma[0] == 700 &&
          s.usba_current_low_ma[0] == 0 && s.usba_current_high_ma[1] == 1500 && s.usba_voltage_high_mv[1] == 39843);
    CHECK("version 3: only the profile Default exists, no port follows one",
          strcmp(s.pd_library_name[0], "Default") == 0 && s.pd_library_name[1][0] == '\0' &&
          s.pd_library_name[3][0] == '\0' && s.pd_profile_source[0] == 0 &&
          memcmp(s.pd_library[0], s.pd_profile[0], SETTINGS_PD_PROFILE_BYTES) == 0);
  }

  {
    /* Record of layout version 4 from a firmware that named every profile:
       the unnamed defaults "Profile 2".."Profile 4" are removed unless a port
       follows them. */
    static settings_t old;
    nvm_store_t st = { CFG_SETTINGS_ADDR_COPY_A, CFG_SETTINGS_ADDR_COPY_B, CFG_SETTINGS_AREA_SIZE, 0x4D4E4450UL, 4,
                       (uint16_t)offsetof(settings_t, cal_pd) };

    memset(g_ee + CFG_SETTINGS_ADDR_COPY_A, 0xFF, 2 * CFG_SETTINGS_AREA_SIZE);
    settings_get(&old);
    for (unsigned i = 0; i < CFG_PD_LIBRARY_COUNT; i++)
    {
      snprintf(old.pd_library_name[i], SETTINGS_NAME_MAX, "Profile %u", i + 1);
    }
    strcpy(old.pd_library_name[2], "Laptop");
    old.pd_profile_source[1] = 4;
    old.cal_pd[0].gain_ppm = 123;
    CHECK("version 4 record written", nvm_store_save(&st, &old));
    reboot();
    settings_get(&s);
    CHECK("version 4: Profile 1 becomes Default, unused Profile 2 removed, own and followed profiles kept",
          strcmp(s.pd_library_name[0], "Default") == 0 && s.pd_library_name[1][0] == '\0' &&
          strcmp(s.pd_library_name[2], "Laptop") == 0 && strcmp(s.pd_library_name[3], "Profile 4") == 0 &&
          s.pd_profile_source[1] == 4);
    CHECK("version 4: PD voltage calibration gets gain 1 and offset 0",
          s.cal_pd[0].gain_ppm == 1000000 && s.cal_pd[0].offset == 0 && s.cal_pd[3].gain_ppm == 1000000);
  }

  /* Calibration coefficients and factory calibration. */
  CHECK("calibration neutral", calibration_apply(CAL_VIN, 18000) == 18000);
  CHECK("calibration set", calibration_set(CAL_VIN, 1010000, -50) && calibration_apply(CAL_VIN, 18000) == 18130);
  calibration_get(CAL_VIN, &ci);
  CHECK("raw and calibrated value kept",
        ci.raw == 18000 && ci.value == 18130 && ci.gain_ppm == 1010000 && ci.offset == -50);
  CHECK("negative reading",
        calibration_set(CAL_INPUT_CURRENT, 990000, 3) && calibration_apply(CAL_INPUT_CURRENT, -1000) == -987);
  CHECK("gain outside the limits refused",
        !calibration_set(CAL_VIN, 100, 0) && !calibration_set(CAL_VIN, 1000000, 200000) &&
        calibration_apply(CAL_VIN, 18000) == 18130);
  CHECK("PD voltage calibration set", calibration_set(CAL_PD2_VOLTAGE, 1000000, 60));
  save();
  reboot();
  CHECK("calibration persists", calibration_apply(CAL_VIN, 18000) == 18130);
  CHECK("PD voltage calibration persists", calibration_apply(CAL_PD2_VOLTAGE, 4890) == 4950 &&
        calibration_apply(CAL_PD1_VOLTAGE, 4890) == 4890);
  CHECK("no factory calibration yet", !calibration_factory_present());
  CHECK("store factory calibration", calibration_store_factory() && calibration_factory_present());
  calibration_set(CAL_VIN, 1200000, 0);
  CHECK("user adjustment", calibration_apply(CAL_VIN, 10000) == 12000);
  calibration_restore_factory();
  CHECK("restore factory calibration", calibration_apply(CAL_VIN, 18000) == 18130);
  {
    /* Factory calibration of record version 1: the first 8 channels only. */
    settings_cal_t old[SETTINGS_CAL_BASE_CHANNELS];
    nvm_store_t st = { CFG_NVM_ADDR_FACTORY_CAL_A, CFG_NVM_ADDR_FACTORY_CAL_B, CFG_NVM_SMALL_AREA_SIZE, 0x4C41434EUL,
                       1, (uint16_t)sizeof(old) };

    for (unsigned i = 0; i < SETTINGS_CAL_BASE_CHANNELS; i++)
    {
      old[i].gain_ppm = 1000000;
      old[i].offset = 0;
    }
    old[CAL_VIN].offset = 70;
    memset(g_ee + CFG_NVM_ADDR_FACTORY_CAL_A, 0xFF, 2 * CFG_NVM_SMALL_AREA_SIZE);
    CHECK("version 1 factory calibration written", nvm_store_save(&st, old));
    reboot();
    calibration_restore_factory();
    CHECK("version 1 factory calibration accepted, PD channels neutral",
          calibration_factory_present() && calibration_apply(CAL_VIN, 18000) == 18070 &&
          calibration_apply(CAL_PD2_VOLTAGE, 4890) == 4890);
    /* The following tests expect the factory calibration stored above. */
    CHECK("factory calibration stored again",
          calibration_set(CAL_VIN, 1010000, -50) && calibration_store_factory());
  }

  /* Factory information. */
  identity_derive(123456, text, mac);
  CHECK("SN123456 gives 02:50:44:12:34:56",
        strcmp(text, "SN123456") == 0 && memcmp(mac, "\x02\x50\x44\x12\x34\x56", 6) == 0);
  identity_derive(42, text, mac);
  CHECK("leading zeros are kept", strcmp(text, "SN000042") == 0 && memcmp(mac, "\x02\x50\x44\x00\x00\x42", 6) == 0);
  identity_serial(serial, sizeof serial);
  identity_mac(mac);
  identity_derive((uint32_t)strtoul(&serial[2], NULL, 10), text, mac2);
  CHECK("serial number created from the unique ID", strlen(serial) == 8 && strspn(&serial[2], "0123456789") == 6);
  CHECK("MAC address holds the serial number digits", strcmp(text, serial) == 0 && memcmp(mac, mac2, 6) == 0);
  CHECK("invalid hardware revision refused", !identity_store_revision("") && !identity_store_revision("has space"));
  CHECK("hardware revision stored", identity_store_revision("1.0.1"));
  memset(&g_ee[CFG_NVM_ADDR_FACTORY_A], 0xFF, CFG_NVM_SMALL_AREA_SIZE);
  reboot();
  identity_serial(text, sizeof text);
  identity_mac(mac2);
  CHECK("factory information read from the second copy", strcmp(text, serial) == 0 && memcmp(mac, mac2, 6) == 0);
  identity_hw_revision(text, sizeof text);
  CHECK("hardware revision from the factory record", strcmp(text, "1.0.1") == 0);

  /* Factory reset. */
  settings_get(&s);
  strcpy(s.label, "to be reset");
  settings_set(&s);
  calibration_set(CAL_VIN, 1500000, 0);
  settings_factory_reset();
  calibration_restore_factory();
  settings_process();
  reboot();
  settings_get(&s);
  identity_serial(text, sizeof text);
  CHECK("factory reset: configuration back to defaults",
        strcmp(s.label, CFG_DEVICE_LABEL_DEFAULT) == 0 && s.usba_enable_mask == 0);
  CHECK("factory reset keeps serial number and factory calibration",
        strcmp(text, serial) == 0 && calibration_apply(CAL_VIN, 18000) == 18130);

  /* Password. */
  CHECK("no password: protection cannot be switched on",
        !auth_enabled() && auth_set_enabled(true) == AUTH_ERR_NO_PASSWORD && auth_verify("x") == AUTH_ERR_NO_PASSWORD);
  CHECK("short password refused", auth_set_password("short") == AUTH_ERR_POLICY && !auth_password_is_set());
  g_random_fail = 1;
  CHECK("no password without random salt",
        auth_set_password("correct horse") == AUTH_ERR_RANDOM && !auth_password_is_set());
  g_random_fail = 0;
  CHECK("password set", auth_set_password("correct horse") == AUTH_OK && auth_password_is_set() && !auth_enabled());
  CHECK("password is not stored", !contains("correct horse") && !contains("correct"));
  memcpy(hash1, &g_ee[CFG_NVM_ADDR_AUTH_A + 12 + 24], 32);
  CHECK("right password accepted", auth_verify("correct horse") == AUTH_OK);
  CHECK("wrong password refused", auth_verify("correct horsf") == AUTH_ERR_PASSWORD);
  CHECK("attempts throttled after a failure", auth_verify("correct horse") == AUTH_ERR_THROTTLED);
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;
  CHECK("accepted again after the delay", auth_verify("correct horse") == AUTH_OK);
  CHECK("protection on", auth_set_enabled(true) == AUTH_OK && auth_enabled());

  /* Sessions. */
  CHECK("login gives a token", auth_login("correct horse", token) == AUTH_OK && strlen(token) == AUTH_TOKEN_CHARS);
  CHECK("session valid", auth_session_valid(token));
  {
    char t3[80];

    snprintf(t3, sizeof t3, "%s; other=1", token);
    CHECK("token inside a cookie header accepted", auth_session_valid(t3));
    snprintf(t3, sizeof t3, "%sab", token);
    CHECK("longer string is not a token", !auth_session_valid(t3));
  }
  strcpy(token2, token);
  token2[5] = (token2[5] == 'a') ? 'b' : 'a';
  CHECK("other tokens invalid",
        !auth_session_valid(token2) && !auth_session_valid("") && !auth_session_valid(NULL) &&
        !auth_session_valid("00000000000000000000000000000000"));
  g_uptime += CFG_AUTH_SESSION_IDLE_S - 1;
  CHECK("session alive before the idle time", auth_session_valid(token));
  g_uptime += CFG_AUTH_SESSION_IDLE_S + 1;
  CHECK("session expires", !auth_session_valid(token));
  auth_login("correct horse", token);
  auth_login("correct horse", token2);
  CHECK("two sessions, different tokens",
        strcmp(token, token2) != 0 && auth_session_valid(token) && auth_session_valid(token2));
  auth_logout(token);
  CHECK("logout ends one session", !auth_session_valid(token) && auth_session_valid(token2));
  CHECK("login with wrong password", auth_login("nope nope", token) == AUTH_ERR_PASSWORD);
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;
  CHECK("repeated check (scraper): right",
        auth_verify_repeated("correct horse") && auth_verify_repeated("correct horse"));
  CHECK("repeated check: wrong", !auth_verify_repeated("correct horsf"));
  CHECK("repeated check: right one still accepted while throttled", auth_verify_repeated("correct horse"));
  g_now += CFG_AUTH_FAIL_DELAY_MS + 1;

  /* The password record across restart, factory reset, switching off and password change. */
  reboot();
  CHECK("restart: protection and password kept", auth_enabled() && auth_verify("correct horse") == AUTH_OK);
  settings_factory_reset();
  settings_process();
  reboot();
  CHECK("factory reset of the configuration keeps the password record", auth_enabled() && auth_password_is_set());
  CHECK("protection off keeps the hash",
        auth_set_enabled(false) == AUTH_OK && !auth_enabled() && auth_password_is_set() &&
        auth_set_enabled(true) == AUTH_OK && auth_verify("correct horse") == AUTH_OK);
  auth_login("correct horse", token);
  CHECK("password change", auth_set_password("correct horse") == AUTH_OK && !auth_session_valid(token));
  CHECK("same password, new salt, different hash",
        memcmp(hash1, &g_ee[CFG_NVM_ADDR_AUTH_A + 12 + 24], 32) != 0 ||
        memcmp(hash1, &g_ee[CFG_NVM_ADDR_AUTH_B + 12 + 24], 32) != 0);
  CHECK("old sessions closed, protection still on", auth_enabled() && auth_verify("correct horse") == AUTH_OK);
  g_ee[CFG_NVM_ADDR_AUTH_A + 30] ^= 1;
  g_ee[CFG_NVM_ADDR_AUTH_B + 30] ^= 1;
  reboot();
  CHECK("both password copies damaged: reported as no password (recovery over USB)",
        !auth_enabled() && !auth_password_is_set());

  CHECK("reserved EEPROM areas untouched",
        region_blank(0x0340, 0x03FF) && region_blank(0x0C00, 0x7FFF) && region_blank(0x000C, 0x003F));
  printf("failures: %d\n", fails);
  return fails;
}
