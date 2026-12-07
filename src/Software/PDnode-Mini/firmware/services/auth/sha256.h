/**
 * @file    sha256.h
 * @brief   SHA-256, HMAC-SHA-256 and PBKDF2-HMAC-SHA-256 in software.
 *
 * Used for the password hash of the web interface. The HASH peripheral of
 * the MCU is not part of the STM32CubeMX2 configuration, and the amount of
 * data is small, so a software implementation is sufficient.
 * Algorithms: FIPS 180-4 (SHA-256), RFC 2104 (HMAC), RFC 8018 (PBKDF2).
 */

#ifndef SHA256_H
#define SHA256_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SHA256_DIGEST_SIZE  32U  /**< Size of a SHA-256 digest in bytes. */
#define SHA256_BLOCK_SIZE   64U  /**< Size of a SHA-256 input block in bytes. */

/** State of a SHA-256 calculation. */
typedef struct
{
  uint32_t state[8];                   /**< Intermediate hash value. */
  uint64_t length;                     /**< Number of message bytes processed. */
  uint8_t  buffer[SHA256_BLOCK_SIZE];  /**< Input not yet processed. */
} sha256_ctx_t;

/**
 * @brief  Start a SHA-256 calculation.
 * @param  ctx  Calculation state.
 * @return None
 */
void sha256_init(sha256_ctx_t *ctx);

/**
 * @brief  Add data to a SHA-256 calculation.
 * @param  ctx   Calculation state.
 * @param  data  Data.
 * @param  len   Number of bytes.
 * @return None
 */
void sha256_update(sha256_ctx_t *ctx, const void *data, size_t len);

/**
 * @brief  Finish a SHA-256 calculation.
 * @param  ctx     Calculation state; unusable afterwards.
 * @param  digest  Receives the digest.
 * @return None
 */
void sha256_final(sha256_ctx_t *ctx, uint8_t digest[SHA256_DIGEST_SIZE]);

/**
 * @brief  Derive a 32-byte key from a password with PBKDF2-HMAC-SHA-256.
 * @param  password      Password.
 * @param  password_len  Length of the password in bytes.
 * @param  salt          Salt.
 * @param  salt_len      Length of the salt in bytes.
 * @param  iterations    Iteration count, at least 1.
 * @param  key           Receives the derived key.
 * @return None
 */
void pbkdf2_hmac_sha256(const void *password, size_t password_len, const void *salt, size_t salt_len,
                        uint32_t iterations, uint8_t key[SHA256_DIGEST_SIZE]);

#ifdef __cplusplus
}
#endif

#endif /* SHA256_H */
