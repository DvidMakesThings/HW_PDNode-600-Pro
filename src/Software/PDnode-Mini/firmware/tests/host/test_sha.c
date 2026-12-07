/**
 * @file    test_sha.c
 * @brief   PC-side test of SHA-256 and PBKDF2-HMAC-SHA-256 (services/auth/sha256.c)
 *          against published test vectors.
 *
 * Every check prints one line "PASS <name>" or "FAIL <name>". The exit code
 * is the number of failed checks.
 */

#include <stdio.h>
#include <string.h>

#include "sha256.h"

/**
 * @brief  Convert a 32-byte digest into lower-case hexadecimal text.
 * @param  d    Digest, 32 bytes.
 * @param  out  Receives 64 characters and the terminating zero.
 * @return None
 */
static void hex(const unsigned char *d, char *out)
{
  for (int i = 0; i < 32; i++)
  {
    sprintf(out + 2 * i, "%02x", d[i]);
  }
}

/**
 * @brief  Compare a digest with the expected value and print the result line.
 *         The digest that was calculated is printed when it differs.
 * @param  name    Name of the check.
 * @param  d       Calculated digest, 32 bytes.
 * @param  expect  Expected digest as 64 lower-case hexadecimal characters.
 * @return 0 when the digest is the expected one, otherwise 1.
 */
static int check(const char *name, const unsigned char *d, const char *expect)
{
  char h[65];
  hex(d, h);
  int ok = strcmp(h, expect) == 0;
  printf("%s %s\n", ok ? "PASS" : "FAIL", name);
  if (!ok)
  {
    printf("   got %s\n", h);
  }
  return !ok;
}

/**
 * @brief  Run the checks: four SHA-256 vectors (empty message, "abc", a
 *         message of two blocks, one million times "a" fed in pieces of 1000
 *         bytes) and four PBKDF2-HMAC-SHA-256 vectors with 1, 2 and 4096
 *         iterations.
 * @param  None
 * @return Number of failed checks.
 */
int main(void)
{
  unsigned char d[32];
  sha256_ctx_t c;
  int fails = 0;
  static char big[1000];

  sha256_init(&c);
  sha256_final(&c, d);
  fails += check("sha256 empty", d, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

  sha256_init(&c);
  sha256_update(&c, "abc", 3);
  sha256_final(&c, d);
  fails += check("sha256 abc", d, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

  sha256_init(&c);
  sha256_update(&c, "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56);
  sha256_final(&c, d);
  fails += check("sha256 two-block message", d, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

  memset(big, 'a', sizeof big);
  sha256_init(&c);
  for (int i = 0; i < 1000; i++)
  {
    sha256_update(&c, big, 1000);
  }
  sha256_final(&c, d);
  fails += check("sha256 one million a", d, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

  pbkdf2_hmac_sha256("password", 8, "salt", 4, 1, d);
  fails += check("pbkdf2 1 iteration", d, "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");

  pbkdf2_hmac_sha256("password", 8, "salt", 4, 2, d);
  fails += check("pbkdf2 2 iterations", d, "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");

  pbkdf2_hmac_sha256("password", 8, "salt", 4, 4096, d);
  fails += check("pbkdf2 4096 iterations", d, "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a");

  pbkdf2_hmac_sha256("passwordPASSWORDpassword", 24, "saltSALTsaltSALTsaltSALTsaltSALTsalt", 36, 4096, d);
  fails += check("pbkdf2 long password and salt", d,
                 "348c89dbcbd32b2f32d814b8116e84cf2b17347ebc1800181c4e2a1fb8dd53e1");

  printf("failures: %d\n", fails);
  return fails;
}
