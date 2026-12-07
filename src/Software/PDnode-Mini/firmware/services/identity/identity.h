/**
 * @file    identity.h
 * @brief   Factory information of the device: serial number, MAC address and
 *          hardware revision.
 *
 * The factory information is a record of its own in the EEPROM (CONFIG.h,
 * section B5). It is not touched by a factory reset or a firmware update.
 *
 * Serial number and MAC address are derived once from the 96-bit unique ID of
 * the MCU and then stored in the record:
 *  - serial number "SNdddddd": six decimal digits, the CRC-32 of the unique
 *    ID modulo 1000000;
 *  - MAC address 02:50:44:xx:xx:xx: locally administered prefix with the
 *    ASCII codes of "PD", followed by the six digits of the serial number in
 *    BCD. SN123456 gives 02:50:44:12:34:56.
 * A record without these two values is completed at the start. The hardware
 * revision is CFG_HW_VERSION unless another one was stored with the "mfg"
 * command of the USB command line.
 */

#ifndef IDENTITY_H
#define IDENTITY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IDENTITY_SERIAL_MAX    24U  /**< Serial number including terminator. */
#define IDENTITY_REVISION_MAX  8U   /**< Hardware revision including terminator. */

/**
 * @brief  Derive serial number and MAC address from a number.
 * @param  number  Number of the unit, 0..999999.
 * @param  serial  Receives "SN" and six decimal digits, terminated.
 * @param  mac     Receives the MAC address.
 * @return None
 */
void identity_derive(uint32_t number, char serial[IDENTITY_SERIAL_MAX], uint8_t mac[6]);

/**
 * @brief  Load the factory information from the EEPROM. A record that is
 *         missing or holds no serial number of the form SNdddddd is created
 *         from the unique ID of the MCU and stored. Called from a task.
 * @param  None
 * @return true when the factory information is stored in the EEPROM.
 */
bool identity_load(void);

/**
 * @brief  Serial number of the device.
 * @param  out   Receives the text.
 * @param  size  Size of out.
 * @return None
 */
void identity_serial(char *out, size_t size);

/**
 * @brief  MAC address of the device.
 * @param  mac  Receives the six bytes.
 * @return None
 */
void identity_mac(uint8_t mac[6]);

/**
 * @brief  Hardware revision of the device.
 * @param  out   Receives the text.
 * @param  size  Size of out.
 * @return None
 */
void identity_hw_revision(char *out, size_t size);

/**
 * @brief  Store another hardware revision in the factory information.
 * @param  revision  Hardware revision, 1..IDENTITY_REVISION_MAX-1 printable
 *                   characters.
 * @return true when the record was written.
 */
bool identity_store_revision(const char *revision);

#ifdef __cplusplus
}
#endif

#endif /* IDENTITY_H */
