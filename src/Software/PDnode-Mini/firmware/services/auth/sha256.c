/**
 * @file    sha256.c
 * @brief   SHA-256, HMAC-SHA-256 and PBKDF2-HMAC-SHA-256 in software.
 */

#include "sha256.h"

#include <string.h>

/** Round constants (FIPS 180-4, section 4.2.2). */
static const uint32_t s_k[64] =
{
  0x428a2f98UL, 0x71374491UL, 0xb5c0fbcfUL, 0xe9b5dba5UL, 0x3956c25bUL, 0x59f111f1UL, 0x923f82a4UL, 0xab1c5ed5UL,
  0xd807aa98UL, 0x12835b01UL, 0x243185beUL, 0x550c7dc3UL, 0x72be5d74UL, 0x80deb1feUL, 0x9bdc06a7UL, 0xc19bf174UL,
  0xe49b69c1UL, 0xefbe4786UL, 0x0fc19dc6UL, 0x240ca1ccUL, 0x2de92c6fUL, 0x4a7484aaUL, 0x5cb0a9dcUL, 0x76f988daUL,
  0x983e5152UL, 0xa831c66dUL, 0xb00327c8UL, 0xbf597fc7UL, 0xc6e00bf3UL, 0xd5a79147UL, 0x06ca6351UL, 0x14292967UL,
  0x27b70a85UL, 0x2e1b2138UL, 0x4d2c6dfcUL, 0x53380d13UL, 0x650a7354UL, 0x766a0abbUL, 0x81c2c92eUL, 0x92722c85UL,
  0xa2bfe8a1UL, 0xa81a664bUL, 0xc24b8b70UL, 0xc76c51a3UL, 0xd192e819UL, 0xd6990624UL, 0xf40e3585UL, 0x106aa070UL,
  0x19a4c116UL, 0x1e376c08UL, 0x2748774cUL, 0x34b0bcb5UL, 0x391c0cb3UL, 0x4ed8aa4aUL, 0x5b9cca4fUL, 0x682e6ff3UL,
  0x748f82eeUL, 0x78a5636fUL, 0x84c87814UL, 0x8cc70208UL, 0x90befffaUL, 0xa4506cebUL, 0xbef9a3f7UL, 0xc67178f2UL
};

/**
 * @brief  Rotate a 32-bit value to the right.
 * @param  value  Value.
 * @param  bits   Number of bit positions, 1..31.
 * @return Rotated value.
 */
static uint32_t rotr(uint32_t value, uint32_t bits)
{
  return (value >> bits) | (value << (32U - bits));
}

/**
 * @brief  Process one 64-byte block.
 * @param  state  Intermediate hash value, updated.
 * @param  block  Input block.
 * @return None
 */
static void compress(uint32_t state[8], const uint8_t block[SHA256_BLOCK_SIZE])
{
  uint32_t w[64];
  uint32_t v[8];

  for (size_t i = 0U; i < 16U; i++)
  {
    w[i] = ((uint32_t)block[4U * i] << 24) | ((uint32_t)block[(4U * i) + 1U] << 16) |
           ((uint32_t)block[(4U * i) + 2U] << 8) | (uint32_t)block[(4U * i) + 3U];
  }
  for (size_t i = 16U; i < 64U; i++)
  {
    uint32_t s0 = rotr(w[i - 15U], 7U) ^ rotr(w[i - 15U], 18U) ^ (w[i - 15U] >> 3);
    uint32_t s1 = rotr(w[i - 2U], 17U) ^ rotr(w[i - 2U], 19U) ^ (w[i - 2U] >> 10);

    w[i] = w[i - 16U] + s0 + w[i - 7U] + s1;
  }
  (void)memcpy(v, state, sizeof(v));

  for (size_t i = 0U; i < 64U; i++)
  {
    uint32_t s1 = rotr(v[4], 6U) ^ rotr(v[4], 11U) ^ rotr(v[4], 25U);
    uint32_t ch = (v[4] & v[5]) ^ (~v[4] & v[6]);
    uint32_t t1 = v[7] + s1 + ch + s_k[i] + w[i];
    uint32_t s0 = rotr(v[0], 2U) ^ rotr(v[0], 13U) ^ rotr(v[0], 22U);
    uint32_t maj = (v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]);
    uint32_t t2 = s0 + maj;

    v[7] = v[6];
    v[6] = v[5];
    v[5] = v[4];
    v[4] = v[3] + t1;
    v[3] = v[2];
    v[2] = v[1];
    v[1] = v[0];
    v[0] = t1 + t2;
  }
  for (size_t i = 0U; i < 8U; i++)
  {
    state[i] += v[i];
  }
}

/**
 * @brief  Start a SHA-256 calculation.
 * @param  ctx  Calculation state.
 * @return None
 */
void sha256_init(sha256_ctx_t *ctx)
{
  static const uint32_t initial[8] =
  {
    0x6a09e667UL, 0xbb67ae85UL, 0x3c6ef372UL, 0xa54ff53aUL, 0x510e527fUL, 0x9b05688cUL, 0x1f83d9abUL, 0x5be0cd19UL
  };

  (void)memcpy(ctx->state, initial, sizeof(ctx->state));
  ctx->length = 0U;
}

/**
 * @brief  Add data to a SHA-256 calculation.
 * @param  ctx   Calculation state.
 * @param  data  Data.
 * @param  len   Number of bytes.
 * @return None
 */
void sha256_update(sha256_ctx_t *ctx, const void *data, size_t len)
{
  const uint8_t *bytes = (const uint8_t *)data;
  size_t used = (size_t)(ctx->length % SHA256_BLOCK_SIZE);

  ctx->length += len;
  while (len > 0U)
  {
    size_t chunk = SHA256_BLOCK_SIZE - used;

    if (chunk > len)
    {
      chunk = len;
    }
    (void)memcpy(&ctx->buffer[used], bytes, chunk);
    used += chunk;
    bytes += chunk;
    len -= chunk;
    if (used == SHA256_BLOCK_SIZE)
    {
      compress(ctx->state, ctx->buffer);
      used = 0U;
    }
  }
}

/**
 * @brief  Finish a SHA-256 calculation.
 * @param  ctx     Calculation state; unusable afterwards.
 * @param  digest  Receives the digest.
 * @return None
 */
void sha256_final(sha256_ctx_t *ctx, uint8_t digest[SHA256_DIGEST_SIZE])
{
  uint64_t bits = ctx->length * 8U;
  size_t used = (size_t)(ctx->length % SHA256_BLOCK_SIZE);

  /* Padding: a single 1 bit, zeros, then the message length in bits. */
  ctx->buffer[used] = 0x80U;
  used++;
  if (used > (SHA256_BLOCK_SIZE - 8U))
  {
    (void)memset(&ctx->buffer[used], 0, SHA256_BLOCK_SIZE - used);
    compress(ctx->state, ctx->buffer);
    used = 0U;
  }
  (void)memset(&ctx->buffer[used], 0, (SHA256_BLOCK_SIZE - 8U) - used);
  for (size_t i = 0U; i < 8U; i++)
  {
    ctx->buffer[(SHA256_BLOCK_SIZE - 1U) - i] = (uint8_t)(bits >> (8U * i));
  }
  compress(ctx->state, ctx->buffer);

  for (size_t i = 0U; i < 8U; i++)
  {
    digest[4U * i] = (uint8_t)(ctx->state[i] >> 24);
    digest[(4U * i) + 1U] = (uint8_t)(ctx->state[i] >> 16);
    digest[(4U * i) + 2U] = (uint8_t)(ctx->state[i] >> 8);
    digest[(4U * i) + 3U] = (uint8_t)ctx->state[i];
  }
}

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
                        uint32_t iterations, uint8_t key[SHA256_DIGEST_SIZE])
{
  static const uint8_t block_index[4] = { 0U, 0U, 0U, 1U };
  sha256_ctx_t inner_start;
  sha256_ctx_t outer_start;
  sha256_ctx_t ctx;
  uint8_t pad[SHA256_BLOCK_SIZE];
  uint8_t u[SHA256_DIGEST_SIZE];

  /* HMAC key: the password, hashed when it is longer than one block. */
  (void)memset(pad, 0, sizeof(pad));
  if (password_len > SHA256_BLOCK_SIZE)
  {
    sha256_init(&ctx);
    sha256_update(&ctx, password, password_len);
    sha256_final(&ctx, pad);
  }
  else
  {
    (void)memcpy(pad, password, password_len);
  }

  /* The states after the inner and the outer pad block are the same for
     every HMAC of the derivation and are calculated once. */
  for (size_t i = 0U; i < sizeof(pad); i++)
  {
    pad[i] ^= 0x36U;
  }
  sha256_init(&inner_start);
  sha256_update(&inner_start, pad, sizeof(pad));
  for (size_t i = 0U; i < sizeof(pad); i++)
  {
    pad[i] ^= (uint8_t)(0x36U ^ 0x5CU);
  }
  sha256_init(&outer_start);
  sha256_update(&outer_start, pad, sizeof(pad));

  /* U1 = HMAC(password, salt || INT(1)); a 32-byte key is one block. */
  ctx = inner_start;
  sha256_update(&ctx, salt, salt_len);
  sha256_update(&ctx, block_index, sizeof(block_index));
  sha256_final(&ctx, u);
  ctx = outer_start;
  sha256_update(&ctx, u, sizeof(u));
  sha256_final(&ctx, u);
  (void)memcpy(key, u, SHA256_DIGEST_SIZE);

  /* Un = HMAC(password, Un-1); key = U1 xor U2 xor ... */
  for (uint32_t n = 1U; n < iterations; n++)
  {
    ctx = inner_start;
    sha256_update(&ctx, u, sizeof(u));
    sha256_final(&ctx, u);
    ctx = outer_start;
    sha256_update(&ctx, u, sizeof(u));
    sha256_final(&ctx, u);
    for (size_t i = 0U; i < SHA256_DIGEST_SIZE; i++)
    {
      key[i] ^= u[i];
    }
  }

  /* Remove key material from the stack. */
  (void)memset(pad, 0, sizeof(pad));
  (void)memset(&inner_start, 0, sizeof(inner_start));
  (void)memset(&outer_start, 0, sizeof(outer_start));
  (void)memset(&ctx, 0, sizeof(ctx));
}
