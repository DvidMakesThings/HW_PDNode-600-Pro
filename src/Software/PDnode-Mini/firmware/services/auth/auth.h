/**
 * @file    auth.h
 * @brief   Password protection of the web interface.
 *
 * Password
 * --------
 * The password is never stored. The EEPROM holds a record of its own
 * (CONFIG.h, section B5) with the protection switch, a random 16-byte salt,
 * the algorithm identifier, the iteration count and the 32-byte hash
 * PBKDF2-HMAC-SHA-256(password, salt, iterations). The record is independent
 * of the user configuration: it survives restarts, firmware updates and a
 * factory reset of the configuration.
 *
 * Switching the protection off keeps the hash, so it can be switched on again
 * without setting a new password. It can only be switched on when a password
 * has been set.
 *
 * Sessions
 * --------
 * A successful login creates a session identified by a random 128-bit token.
 * A session ends by logout, after CFG_AUTH_SESSION_IDLE_S without a request,
 * with a password change and with a restart. After a wrong password further
 * attempts are refused for CFG_AUTH_FAIL_DELAY_MS.
 *
 * Recovery
 * --------
 * The command line on the management USB port needs physical access to the
 * device and is not password protected. It can set a new password and switch
 * the protection on or off (commands "passwd" and "auth").
 */

#ifndef AUTH_H
#define AUTH_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AUTH_TOKEN_CHARS  32U  /**< Length of a session token (hexadecimal characters). */

/** Result codes of the authentication functions. */
typedef enum
{
  AUTH_OK = 0,           /**< Success. */
  AUTH_ERR_PASSWORD,     /**< Wrong password. */
  AUTH_ERR_POLICY,       /**< New password too short, too long or not printable ASCII. */
  AUTH_ERR_NO_PASSWORD,  /**< No password has been set. */
  AUTH_ERR_THROTTLED,    /**< Too soon after a failed attempt. */
  AUTH_ERR_STORAGE,      /**< The record could not be written to the EEPROM. */
  AUTH_ERR_RANDOM        /**< The random number generator failed. */
} auth_result_t;

/**
 * @brief  Create the mutex. Call once before the scheduler starts.
 * @param  None
 * @return None
 */
void auth_init(void);

/**
 * @brief  Load the authentication record from the EEPROM. Called from a task.
 * @param  None
 * @return true when a record was found; false means "no password, protection
 *         off".
 */
bool auth_load(void);

/**
 * @brief  State of the protection switch.
 * @param  None
 * @return true when the web interface requires a login.
 */
bool auth_enabled(void);

/**
 * @brief  Existence of a password hash.
 * @param  None
 * @return true when a password has been set.
 */
bool auth_password_is_set(void);

/**
 * @brief  Compare a password with the stored hash.
 * @param  password  Password to check.
 * @return ::AUTH_OK, ::AUTH_ERR_PASSWORD, ::AUTH_ERR_NO_PASSWORD or
 *         ::AUTH_ERR_THROTTLED.
 */
auth_result_t auth_verify(const char *password);

/**
 * @brief  Set a new password: new salt, new hash, all sessions end. The
 *         caller is responsible for checking the current password first
 *         where that is required.
 * @param  password  New password, CFG_AUTH_PASSWORD_MIN..CFG_AUTH_PASSWORD_MAX
 *                   printable ASCII characters.
 * @return ::AUTH_OK, ::AUTH_ERR_POLICY, ::AUTH_ERR_RANDOM or
 *         ::AUTH_ERR_STORAGE.
 */
auth_result_t auth_set_password(const char *password);

/**
 * @brief  Switch the password protection on or off. The hash is kept.
 * @param  enable  true = require a login.
 * @return ::AUTH_OK, ::AUTH_ERR_NO_PASSWORD (switching on without a
 *         password) or ::AUTH_ERR_STORAGE.
 */
auth_result_t auth_set_enabled(bool enable);

/**
 * @brief  Check a password and open a session.
 * @param  password  Password.
 * @param  token     Receives the session token, AUTH_TOKEN_CHARS characters
 *                   and a terminator.
 * @return ::AUTH_OK or the error of auth_verify() / ::AUTH_ERR_RANDOM.
 */
auth_result_t auth_login(const char *password, char token[AUTH_TOKEN_CHARS + 1U]);

/**
 * @brief  Check a session token and restart the idle time of the session.
 * @param  token  Token as received from the client; may be NULL.
 * @return true when the token belongs to an open session.
 */
bool auth_session_valid(const char *token);

/**
 * @brief  End a session.
 * @param  token  Session token; may be NULL.
 * @return None
 */
void auth_logout(const char *token);

/**
 * @brief  Check a password that a client sends with every request (HTTP
 *         Basic authentication of a metrics scraper). The costly hash is
 *         calculated only when the password differs from the one that was
 *         accepted last.
 * @param  password  Password.
 * @return true when the password is correct.
 */
bool auth_verify_repeated(const char *password);

/**
 * @brief  Text for a result code.
 * @param  result  Result code.
 * @return Constant string.
 */
const char *auth_result_text(auth_result_t result);

#ifdef __cplusplus
}
#endif

#endif /* AUTH_H */
