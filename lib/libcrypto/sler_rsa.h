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

/* RSASSA-PKCS1-v1_5 verification against a raw public key. `digest_info` is the DER DigestInfo prefix
 * for the hash in use (RFC 8017 A.2), `hash` is the digest itself. Returns 0 when the signature is
 * valid, -1 otherwise. */
int sler_rsa_verify_pkcs1(const uint8_t *n_be, size_t n_len, const uint8_t *e_be, size_t e_len,
                          const uint8_t *hash, size_t hash_len, const uint8_t *digest_info,
                          size_t digest_info_len, const uint8_t *sig, size_t sig_len);

/* RSASSA-PSS verification with SHA-256 (RFC 8017 8.1.2), for TLS 1.3's rsa_pss_rsae_sha256
 * CertificateVerify. `hash` is the digest of the message that was signed, `salt_len` the salt length
 * the scheme requires (32 for SHA-256). Returns 0 when the signature is valid, -1 otherwise. */
int sler_rsa_pss_verify(const uint8_t *n_be, size_t n_len, const uint8_t *e_be, size_t e_len,
                        const uint8_t *hash, size_t hash_len, size_t salt_len,
                        const uint8_t *sig, size_t sig_len);

#endif
