#ifndef SLER_RSA_H
#define SLER_RSA_H

/* RSA PKCS#1 v1.5 signing with SHA-256 (RS256), from a PEM private key.
 *
 * Supports PKCS#1 ("RSA PRIVATE KEY") and PKCS#8 ("PRIVATE KEY") PEM blocks, keys up to 4096 bits.
 * Returns 0 on success and writes the signature into `sig`, setting *sig_len to the modulus size.
 * There is no verification here: a signature this produces is checked against OpenSSL. */

#include <stddef.h>
#include <stdint.h>

int sler_rs256_sign(const char *pem_key, const uint8_t *msg, size_t msg_len,
                    uint8_t *sig, size_t *sig_len);

#endif
