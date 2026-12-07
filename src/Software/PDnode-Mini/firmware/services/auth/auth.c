/**
 * @file    auth.c
 * @brief   Password protection of the web interface.
 */

#include "auth.h"

#include <stddef.h>
#include <string.h>

#include "CONFIG.h"
#include "bsp_system.h"
#include "nvm_store.h"
#include "sha256.h"
#include "syslog.h"
#include "FreeRTOS.h"
#include "semphr.h"

#define RECORD_MAGIC      0x41444E50UL  /**< "PNDA", marks the authentication record. */
#define RECORD_VERSION    1U            /**< Layout version of ::auth_record_t. */
#define ALGORITHM_PBKDF2  1U            /**< PBKDF2-HMAC-SHA-256, 32-byte hash. */
#define SALT_SIZE         16U           /**< Salt in bytes. */
#define TOKEN_BYTES       (AUTH_TOKEN_CHARS / 2U)

/** Authentication record as stored in the EEPROM. */
typedef struct
{
  uint8_t  enabled;                   /**< 1 = the web interface requires a login. */
  uint8_t  algorithm;                 /**< ::ALGORITHM_PBKDF2, 0 = no password set. */
  uint8_t  reserved[2];               /**< 0. */
  uint32_t iterations;                /**< Iteration count the hash was made with. */
  uint8_t  salt[SALT_SIZE];           /**< Random salt. */
  uint8_t  hash[SHA256_DIGEST_SIZE];  /**< Password hash. */
} auth_record_t;

/** An open session. */
typedef struct
{
  bool     used;                /**< Entry holds a session. */
  uint8_t  token[TOKEN_BYTES];  /**< Session token. */
  uint32_t last_s;              /**< Uptime of the last request. */
} auth_session_t;

/** Storage of the authentication record. */
static nvm_store_t s_store =
{
  .address_a    = CFG_NVM_ADDR_AUTH_A,
  .address_b    = CFG_NVM_ADDR_AUTH_B,
  .area_size    = CFG_NVM_SMALL_AREA_SIZE,
  .magic        = RECORD_MAGIC,
  .version      = RECORD_VERSION,
  .payload_size = (uint16_t)sizeof(auth_record_t),
};
/** Current record. */
static auth_record_t s_record;
/** Open sessions. */
static auth_session_t s_sessions[CFG_AUTH_SESSION_COUNT];
/** Time of the last wrong password; valid while s_failed is set. */
static uint32_t s_failed_ms;
static bool s_failed;
/** SHA-256(salt || password) of the password accepted last by
 *  auth_verify_repeated(); valid while s_quick_valid is set. */
static uint8_t s_quick[SHA256_DIGEST_SIZE];
static bool s_quick_valid;
/** Mutex protecting the data above, statically allocated. */
static StaticSemaphore_t s_mutex_storage;
static SemaphoreHandle_t s_mutex;

/**
 * @brief  Compare two byte strings in a time that does not depend on the
 *         position of the first difference.
 * @param  a    First string.
 * @param  b    Second string.
 * @param  len  Number of bytes.
 * @return true when the strings are equal.
 */
static bool equal_constant_time(const uint8_t *a, const uint8_t *b, size_t len)
{
  uint8_t difference = 0U;

  for (size_t i = 0U; i < len; i++)
  {
    difference |= (uint8_t)(a[i] ^ b[i]);
  }
  return difference == 0U;
}

/**
 * @brief  Convert a session token from text.
 * @param  text   AUTH_TOKEN_CHARS hexadecimal characters.
 * @param  token  Receives the token.
 * @return true when the text is a well-formed token.
 */
static bool token_from_text(const char *text, uint8_t token[TOKEN_BYTES])
{
  if (text == NULL)
  {
    return false;
  }
  for (size_t i = 0U; i < AUTH_TOKEN_CHARS; i++)
  {
    char c = text[i];
    uint8_t nibble;

    if ((c >= '0') && (c <= '9'))
    {
      nibble = (uint8_t)(c - '0');
    }
    else if ((c >= 'a') && (c <= 'f'))
    {
      nibble = (uint8_t)(c - 'a' + 10);
    }
    else
    {
      return false;
    }
    if ((i % 2U) == 0U)
    {
      token[i / 2U] = (uint8_t)(nibble << 4);
    }
    else
    {
      token[i / 2U] |= nibble;
    }
  }
  /* The token ends here: a longer string is not a token. */
  return (text[AUTH_TOKEN_CHARS] == '\0') || (text[AUTH_TOKEN_CHARS] == ';') || (text[AUTH_TOKEN_CHARS] == ' ') ||
         (text[AUTH_TOKEN_CHARS] == '\r');
}

/**
 * @brief  Close all sessions and forget the cached password check. Caller
 *         holds the mutex.
 * @param  None
 * @return None
 */
static void close_all_sessions(void)
{
  (void)memset(s_sessions, 0, sizeof(s_sessions));
  s_quick_valid = false;
}

/**
 * @brief  Check a password against the stored hash. Caller holds the mutex.
 * @param  password  Password.
 * @return ::AUTH_OK, ::AUTH_ERR_PASSWORD, ::AUTH_ERR_NO_PASSWORD or
 *         ::AUTH_ERR_THROTTLED.
 */
static auth_result_t verify_locked(const char *password)
{
  uint8_t hash[SHA256_DIGEST_SIZE];
  size_t len;

  if (s_record.algorithm != ALGORITHM_PBKDF2)
  {
    return AUTH_ERR_NO_PASSWORD;
  }
  if (s_failed && ((bsp_millis() - s_failed_ms) < CFG_AUTH_FAIL_DELAY_MS))
  {
    return AUTH_ERR_THROTTLED;
  }
  len = (password != NULL) ? strlen(password) : 0U;
  pbkdf2_hmac_sha256(password, len, s_record.salt, sizeof(s_record.salt), s_record.iterations, hash);
  if (!equal_constant_time(hash, s_record.hash, sizeof(hash)))
  {
    s_failed = true;
    s_failed_ms = bsp_millis();
    return AUTH_ERR_PASSWORD;
  }
  s_failed = false;
  return AUTH_OK;
}

/**
 * @brief  Create the mutex. Call once before the scheduler starts.
 * @param  None
 * @return None
 */
void auth_init(void)
{
  s_mutex = xSemaphoreCreateMutexStatic(&s_mutex_storage);
}

/**
 * @brief  Load the authentication record from the EEPROM. Called from a task.
 * @param  None
 * @return true when a record was found; false means "no password, protection
 *         off".
 */
bool auth_load(void)
{
  auth_record_t record;
  bool loaded;

  (void)memset(&record, 0, sizeof(record));
  loaded = nvm_store_load(&s_store, &record);

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (loaded && (record.algorithm == ALGORITHM_PBKDF2) && (record.iterations > 0U))
  {
    s_record = record;
  }
  else
  {
    /* No password: the protection cannot be on. */
    (void)memset(&s_record, 0, sizeof(s_record));
  }
  (void)xSemaphoreGive(s_mutex);
  return loaded;
}

/**
 * @brief  State of the protection switch.
 * @param  None
 * @return true when the web interface requires a login.
 */
bool auth_enabled(void)
{
  return (s_record.enabled != 0U) && (s_record.algorithm == ALGORITHM_PBKDF2);
}

/**
 * @brief  Existence of a password hash.
 * @param  None
 * @return true when a password has been set.
 */
bool auth_password_is_set(void)
{
  return s_record.algorithm == ALGORITHM_PBKDF2;
}

/**
 * @brief  Compare a password with the stored hash.
 * @param  password  Password to check.
 * @return ::AUTH_OK, ::AUTH_ERR_PASSWORD, ::AUTH_ERR_NO_PASSWORD or
 *         ::AUTH_ERR_THROTTLED.
 */
auth_result_t auth_verify(const char *password)
{
  auth_result_t result;

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  result = verify_locked(password);
  (void)xSemaphoreGive(s_mutex);
  return result;
}

/**
 * @brief  Set a new password: new salt, new hash, all sessions end. The
 *         caller is responsible for checking the current password first
 *         where that is required.
 * @param  password  New password, CFG_AUTH_PASSWORD_MIN..CFG_AUTH_PASSWORD_MAX
 *                   printable ASCII characters.
 * @return ::AUTH_OK, ::AUTH_ERR_POLICY, ::AUTH_ERR_RANDOM or
 *         ::AUTH_ERR_STORAGE.
 */
auth_result_t auth_set_password(const char *password)
{
  auth_record_t record;
  size_t len = (password != NULL) ? strlen(password) : 0U;
  auth_result_t result = AUTH_OK;

  if ((len < CFG_AUTH_PASSWORD_MIN) || (len > CFG_AUTH_PASSWORD_MAX))
  {
    return AUTH_ERR_POLICY;
  }
  for (size_t i = 0U; i < len; i++)
  {
    if ((password[i] < ' ') || (password[i] > '~'))
    {
      return AUTH_ERR_POLICY;
    }
  }

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  record = s_record;
  record.algorithm = ALGORITHM_PBKDF2;
  record.iterations = CFG_AUTH_PBKDF2_ITERATIONS;
  if (!bsp_random(record.salt, sizeof(record.salt)))
  {
    result = AUTH_ERR_RANDOM;
  }
  else
  {
    pbkdf2_hmac_sha256(password, len, record.salt, sizeof(record.salt), record.iterations, record.hash);
    if (nvm_store_save(&s_store, &record))
    {
      s_record = record;
      s_failed = false;
      close_all_sessions();
    }
    else
    {
      result = AUTH_ERR_STORAGE;
    }
  }
  (void)xSemaphoreGive(s_mutex);

  if (result == AUTH_OK)
  {
    syslog_write(SYSLOG_WARNING, "AUTH: password changed");
  }
  return result;
}

/**
 * @brief  Switch the password protection on or off. The hash is kept.
 * @param  enable  true = require a login.
 * @return ::AUTH_OK, ::AUTH_ERR_NO_PASSWORD (switching on without a
 *         password) or ::AUTH_ERR_STORAGE.
 */
auth_result_t auth_set_enabled(bool enable)
{
  auth_record_t record;
  auth_result_t result = AUTH_OK;
  bool changed = false;

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  if (enable && (s_record.algorithm != ALGORITHM_PBKDF2))
  {
    result = AUTH_ERR_NO_PASSWORD;
  }
  else if ((s_record.enabled != 0U) != enable)
  {
    record = s_record;
    record.enabled = enable ? 1U : 0U;
    if (nvm_store_save(&s_store, &record))
    {
      s_record = record;
      changed = true;
      if (!enable)
      {
        close_all_sessions();
      }
    }
    else
    {
      result = AUTH_ERR_STORAGE;
    }
  }
  else
  {
    /* Already in the requested state. */
  }
  (void)xSemaphoreGive(s_mutex);

  if (changed)
  {
    syslog_write(SYSLOG_WARNING, "AUTH: password protection %s", enable ? "on" : "off");
  }
  return result;
}

/**
 * @brief  Check a password and open a session.
 * @param  password  Password.
 * @param  token     Receives the session token, AUTH_TOKEN_CHARS characters
 *                   and a terminator.
 * @return ::AUTH_OK or the error of auth_verify() / ::AUTH_ERR_RANDOM.
 */
auth_result_t auth_login(const char *password, char token[AUTH_TOKEN_CHARS + 1U])
{
  static const char digits[] = "0123456789abcdef";
  auth_result_t result;

  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  result = verify_locked(password);
  if (result == AUTH_OK)
  {
    auth_session_t *session = &s_sessions[0];
    uint32_t now = bsp_uptime_s();

    /* A free entry, otherwise the session that was idle longest. */
    for (size_t i = 0U; i < CFG_AUTH_SESSION_COUNT; i++)
    {
      if (!s_sessions[i].used || ((now - s_sessions[i].last_s) > CFG_AUTH_SESSION_IDLE_S))
      {
        session = &s_sessions[i];
        break;
      }
      if ((now - s_sessions[i].last_s) > (now - session->last_s))
      {
        session = &s_sessions[i];
      }
    }
    if (bsp_random(session->token, sizeof(session->token)))
    {
      session->used = true;
      session->last_s = now;
      for (size_t i = 0U; i < TOKEN_BYTES; i++)
      {
        token[2U * i] = digits[session->token[i] >> 4];
        token[(2U * i) + 1U] = digits[session->token[i] & 0x0FU];
      }
      token[AUTH_TOKEN_CHARS] = '\0';
    }
    else
    {
      session->used = false;
      result = AUTH_ERR_RANDOM;
    }
  }
  (void)xSemaphoreGive(s_mutex);

  if (result == AUTH_ERR_PASSWORD)
  {
    syslog_write(SYSLOG_WARNING, "AUTH: login failed");
  }
  return result;
}

/**
 * @brief  Check a session token and restart the idle time of the session.
 * @param  token  Token as received from the client; may be NULL.
 * @return true when the token belongs to an open session.
 */
bool auth_session_valid(const char *token)
{
  uint8_t binary[TOKEN_BYTES];
  uint32_t now = bsp_uptime_s();
  bool valid = false;

  if (!token_from_text(token, binary))
  {
    return false;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  for (size_t i = 0U; i < CFG_AUTH_SESSION_COUNT; i++)
  {
    if (!s_sessions[i].used)
    {
      continue;
    }
    if ((now - s_sessions[i].last_s) > CFG_AUTH_SESSION_IDLE_S)
    {
      s_sessions[i].used = false;   /* expired */
    }
    else if (equal_constant_time(binary, s_sessions[i].token, sizeof(binary)))
    {
      s_sessions[i].last_s = now;
      valid = true;
    }
    else
    {
      /* Another session. */
    }
  }
  (void)xSemaphoreGive(s_mutex);
  return valid;
}

/**
 * @brief  End a session.
 * @param  token  Session token; may be NULL.
 * @return None
 */
void auth_logout(const char *token)
{
  uint8_t binary[TOKEN_BYTES];

  if (!token_from_text(token, binary))
  {
    return;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  for (size_t i = 0U; i < CFG_AUTH_SESSION_COUNT; i++)
  {
    if (s_sessions[i].used && equal_constant_time(binary, s_sessions[i].token, sizeof(binary)))
    {
      s_sessions[i].used = false;
    }
  }
  (void)xSemaphoreGive(s_mutex);
}

/**
 * @brief  Check a password that a client sends with every request (HTTP
 *         Basic authentication of a metrics scraper). The costly hash is
 *         calculated only when the password differs from the one that was
 *         accepted last.
 * @param  password  Password.
 * @return true when the password is correct.
 */
bool auth_verify_repeated(const char *password)
{
  sha256_ctx_t ctx;
  uint8_t quick[SHA256_DIGEST_SIZE];
  bool ok;

  if (password == NULL)
  {
    return false;
  }
  (void)xSemaphoreTake(s_mutex, portMAX_DELAY);
  sha256_init(&ctx);
  sha256_update(&ctx, s_record.salt, sizeof(s_record.salt));
  sha256_update(&ctx, password, strlen(password));
  sha256_final(&ctx, quick);

  ok = s_quick_valid && equal_constant_time(quick, s_quick, sizeof(quick));
  if (!ok && (verify_locked(password) == AUTH_OK))
  {
    (void)memcpy(s_quick, quick, sizeof(s_quick));
    s_quick_valid = true;
    ok = true;
  }
  (void)xSemaphoreGive(s_mutex);
  return ok;
}

/**
 * @brief  Text for a result code.
 * @param  result  Result code.
 * @return Constant string.
 */
const char *auth_result_text(auth_result_t result)
{
  static const char *const text[] = {
    "ok",
    "wrong password",
    "password does not meet the requirements",
    "no password set",
    "too many attempts, try again later",
    "EEPROM write failed",
    "random number generator failed",
  };

  return ((size_t)result < (sizeof(text) / sizeof(text[0]))) ? text[result] : "unknown";
}
