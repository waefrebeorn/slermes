#ifndef SLER_AES_H
#define SLER_AES_H

/* AES with ECB, CBC and GCM, implemented in C11.
 *
 * The GCM path authenticates before it decrypts, so a caller that checks the return code never sees
 * forged plaintext. IV lengths follow the GCM specification's fast path: 96 bits. */

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t rk[240];   /* 15 round keys of 16 bytes */
    int rounds;
    size_t key_len;
} sler_aes;

void sler_aes_init(sler_aes *a, const uint8_t *key, size_t key_len);
void sler_aes_encrypt_block(const sler_aes *a, const uint8_t in[16], uint8_t out[16]);
void sler_aes_decrypt_block(const sler_aes *a, const uint8_t in[16], uint8_t out[16]);

void sler_aes_ecb_encrypt(const sler_aes *a, const uint8_t *in, size_t len, uint8_t *out);
void sler_aes_ecb_decrypt(const sler_aes *a, const uint8_t *in, size_t len, uint8_t *out);

void sler_aes_cbc_encrypt(const sler_aes *a, uint8_t iv[16], const uint8_t *in, size_t len, uint8_t *out);
void sler_aes_cbc_decrypt(const sler_aes *a, uint8_t iv[16], const uint8_t *in, size_t len, uint8_t *out);

void sler_aes_gcm_encrypt(const sler_aes *a, const uint8_t iv[12], const uint8_t *aad, size_t aad_len,
                          const uint8_t *pt, size_t len, uint8_t *ct, uint8_t tag[16]);
int sler_aes_gcm_decrypt(const sler_aes *a, const uint8_t iv[12], const uint8_t *aad, size_t aad_len,
                         const uint8_t *ct, size_t len, const uint8_t tag[16], uint8_t *pt);

/* Arbitrary IV lengths, for callers whose IV is not the 96-bit fast path. */
void sler_aes_gcm_encrypt_iv(const sler_aes *a, const uint8_t *iv, size_t ivlen,
                             const uint8_t *aad, size_t aad_len,
                             const uint8_t *pt, size_t len, uint8_t *ct, uint8_t tag[16]);
int sler_aes_gcm_decrypt_iv(const sler_aes *a, const uint8_t *iv, size_t ivlen,
                            const uint8_t *aad, size_t aad_len,
                            const uint8_t *ct, size_t len, const uint8_t tag[16], uint8_t *pt);

#endif
