/**
 * @file    identity.c
 * @brief   Factory information of the device.
 */

#include "identity.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_system.h"
#include "nvm_store.h"
#include "syslog.h"

#define RECORD_MAGIC    0x59544346UL  /**< "FCTY", marks the factory information record. */
#define RECORD_VERSION  1U            /**< Layout version of ::identity_record_t. */

/** Factory information record as stored in the EEPROM. */
typedef struct
{
  char    serial[IDENTITY_SERIAL_MAX];      /**< Serial number, terminated. */
  char    revision[IDENTITY_REVISION_MAX];  /**< Hardware revision, terminated. */
  uint8_t mac[6];                           /**< MAC address. */
  uint8_t reserved[2];                      /**< 0. */
} identity_record_t;

/** Storage of the factory information record. */
static nvm_store_t s_store =
{
  .address_a    = CFG_NVM_ADDR_FACTORY_A,
  .address_b    = CFG_NVM_ADDR_FACTORY_B,
  .area_size    = CFG_NVM_SMALL_AREA_SIZE,
  .magic        = RECORD_MAGIC,
  .version      = RECORD_VERSION,
  .payload_size = (uint16_t)sizeof(identity_record_t),
};
/** Factory information in use. */
static identity_record_t s_record;
/** true when s_record is stored in the EEPROM. */
static volatile bool s_stored;

/**
 * @brief  Check a text field: printable ASCII without quotation mark and
 *         backslash, not empty, shorter than its field.
 * @param  text  Text.
 * @param  max   Size of the field including terminator.
 * @return true when the text can be stored.
 */
static bool text_ok(const char *text, size_t max)
{
  size_t len = strlen(text);

  if ((len == 0U) || (len >= max))
  {
    return false;
  }
  for (size_t i = 0U; i < len; i++)
  {
    if ((text[i] <= ' ') || (text[i] > '~') || (text[i] == '"') || (text[i] == '\\'))
    {
      return false;
    }
  }
  return true;
}

/**
 * @brief  Tell whether a text is a serial number of the form SNdddddd.
 * @param  text  Text.
 * @return true for "SN" followed by exactly six decimal digits.
 */
static bool serial_ok(const char *text)
{
  if ((strlen(text) != 8U) || (text[0] != 'S') || (text[1] != 'N'))
  {
    return false;
  }
  for (size_t i = 2U; i < 8U; i++)
  {
    if ((text[i] < '0') || (text[i] > '9'))
    {
      return false;
    }
  }
  return true;
}

/**
 * @brief  Derive serial number and MAC address from a number.
 * @param  number  Number of the unit, 0..999999.
 * @param  serial  Receives "SN" and six decimal digits, terminated.
 * @param  mac     Receives the MAC address.
 * @return None
 */
void identity_derive(uint32_t number, char serial[IDENTITY_SERIAL_MAX], uint8_t mac[6])
{
  number %= 1000000UL;
  (void)snprintf(serial, IDENTITY_SERIAL_MAX, "SN%06lu", (unsigned long)number);
  mac[0] = 0x02U;
  mac[1] = (uint8_t)'P';
  mac[2] = (uint8_t)'D';
  for (size_t i = 0U; i < 3U; i++)
  {
    /* Two decimal digits per byte, BCD. */
    mac[3U + i] = (uint8_t)(((uint8_t)(serial[2U + (2U * i)] - '0') << 4) | (uint8_t)(serial[3U + (2U * i)] - '0'));
  }
}

/**
 * @brief  Load the factory information from the EEPROM. A record that is
 *         missing or holds no serial number of the form SNdddddd is created
 *         from the unique ID of the MCU and stored. Called from a task.
 * @param  None
 * @return true when the factory information is stored in the EEPROM.
 */
bool identity_load(void)
{
  identity_record_t record;
  uint32_t uid[3];

  (void)memset(&record, 0, sizeof(record));
  if (nvm_store_load(&s_store, &record))
  {
    record.serial[sizeof(record.serial) - 1U] = '\0';
    record.revision[sizeof(record.revision) - 1U] = '\0';
    s_stored = serial_ok(record.serial);
  }
  if (!s_stored)
  {
    bsp_unique_id(uid);
    identity_derive(bsp_crc32(uid, sizeof(uid)), record.serial, record.mac);
    if (record.revision[0] == '\0')
    {
      (void)strncpy(record.revision, CFG_HW_VERSION, sizeof(record.revision) - 1U);
    }
    s_stored = nvm_store_save(&s_store, &record);
    syslog_write(s_stored ? SYSLOG_WARNING : SYSLOG_ERROR, "factory information %s: %s",
                 s_stored ? "created" : "could not be stored", record.serial);
  }
  s_record = record;
  return s_stored;
}

/**
 * @brief  Serial number of the device.
 * @param  out   Receives the text.
 * @param  size  Size of out.
 * @return None
 */
void identity_serial(char *out, size_t size)
{
  (void)snprintf(out, size, "%s", s_record.serial);
}

/**
 * @brief  MAC address of the device.
 * @param  mac  Receives the six bytes.
 * @return None
 */
void identity_mac(uint8_t mac[6])
{
  (void)memcpy(mac, s_record.mac, sizeof(s_record.mac));
}

/**
 * @brief  Hardware revision of the device.
 * @param  out   Receives the text.
 * @param  size  Size of out.
 * @return None
 */
void identity_hw_revision(char *out, size_t size)
{
  (void)snprintf(out, size, "%s", (s_record.revision[0] != '\0') ? s_record.revision : CFG_HW_VERSION);
}

/**
 * @brief  Store another hardware revision in the factory information.
 * @param  revision  Hardware revision, 1..IDENTITY_REVISION_MAX-1 printable
 *                   characters.
 * @return true when the record was written.
 */
bool identity_store_revision(const char *revision)
{
  identity_record_t record = s_record;
  bool ok;

  if ((revision == NULL) || !text_ok(revision, sizeof(record.revision)) || !serial_ok(record.serial))
  {
    return false;
  }
  (void)memset(record.revision, 0, sizeof(record.revision));
  (void)strncpy(record.revision, revision, sizeof(record.revision) - 1U);

  ok = nvm_store_save(&s_store, &record);
  if (ok)
  {
    s_record = record;
    s_stored = true;
  }
  syslog_write(ok ? SYSLOG_WARNING : SYSLOG_ERROR, "factory information %s", ok ? "stored" : "could not be stored");
  return ok;
}
