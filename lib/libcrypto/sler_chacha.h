#ifndef SLER_CHACHA_H
#define SLER_CHACHA_H

/* ChaCha20 and ChaCha20-Poly1305 (RFC 8439).
 *
 * The AEAD is what TLS 1.3 names TLS_CHACHA20_POLY1305_SHA256; Poly1305 alone is here because the
 * RFC publishes a vector for it that isolates the authenticator from the cipher. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void sler_chacha20_block(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12],
                         uint8_t out[64]);

void sler_chacha20_xor(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12],
                       const uint8_t *in, uint8_t *out, size_t len);

void sler_poly1305(const uint8_t key[32], const uint8_t *msg, size_t len, uint8_t mac[16]);

/* Encrypt then authenticate. Writes plain_len bytes to out and 16 bytes to tag. plain and out may be
 * the same buffer: the keystream is applied byte by byte after the block is generated. */
int sler_chacha20_poly1305_seal(const uint8_t key[32], const uint8_t nonce[12],
                                const uint8_t *aad, size_t aad_len,
                                const uint8_t *plain, size_t plain_len,
                                uint8_t *out, uint8_t tag[16]);

/* Verify then decrypt. Returns 0 on success, -1 when the tag does not match -- and in that case out
 * has not been written. */
int sler_chacha20_poly1305_open(const uint8_t key[32], const uint8_t nonce[12],
                                const uint8_t *aad, size_t aad_len,
                                const uint8_t *ct, size_t ct_len,
                                uint8_t *out, const uint8_t tag[16]);

#ifdef __cplusplus
}
#endif

#endif
