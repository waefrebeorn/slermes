/* HKDF over HMAC-SHA-384, for the TLS_AES_256_GCM_SHA384 suite.
 *
 * TLS 1.3 names suites as AEAD + hash, and the hash is what drives the whole key schedule and the
 * transcript. AES-256-GCM-SHA384 therefore needs SHA-384 HKDF even though the AEAD is still AES-GCM;
 * a client that only implements the SHA-256 variant cannot negotiate it, which is what one large
 * server in our sweep asked for.
 */

#include <string.h>

#include "sler_hash.h"
#include "sler_hkdf.h"

#define SHA384_LEN 48
#define SHA384_BLOCK 128

void sler_hmac_sha384(const void *key, size_t key_len, const void *data, size_t data_len,
                      uint8_t out[SHA384_LEN]) {
    const uint8_t *k_in = (const uint8_t *)key;
    const uint8_t *d_in = (const uint8_t *)data;
    uint8_t k[SHA384_BLOCK];
    memset(k, 0, sizeof k);
    if (key_len > SHA384_BLOCK) {
        sler_sha384(k_in, key_len, k);          /* long keys are hashed first */
    } else if (key_len) {
        memcpy(k, k_in, key_len);
    }

    uint8_t pad[SHA384_BLOCK];
    sler_sha512_ctx st;

    for (int i = 0; i < SHA384_BLOCK; i++) pad[i] = (uint8_t)(k[i] ^ 0x36);
    sler_sha384_init(&st);
    sler_sha512_update(&st, pad, sizeof pad);
    sler_sha512_update(&st, d_in, data_len);
    uint8_t inner[SHA384_LEN];
    sler_sha384_final(&st, inner);

    for (int i = 0; i < SHA384_BLOCK; i++) pad[i] = (uint8_t)(k[i] ^ 0x5c);
    sler_sha384_init(&st);
    sler_sha512_update(&st, pad, sizeof pad);
    sler_sha512_update(&st, inner, sizeof inner);
    sler_sha384_final(&st, out);
}

void sler_hkdf_extract_sha384(uint8_t out[SHA384_LEN], const uint8_t *salt, size_t salt_len,
                              const uint8_t *ikm, size_t ikm_len) {
    static const uint8_t zero_salt[SHA384_LEN];
    if (!salt || salt_len == 0) {
        salt = zero_salt;
        salt_len = SHA384_LEN;
    }
    sler_hmac_sha384(salt, salt_len, ikm, ikm_len, out);
}

int sler_hkdf_expand_sha384(uint8_t *out, size_t out_len, const uint8_t prk[SHA384_LEN],
                            const uint8_t *info, size_t info_len) {
    if (out_len > 255 * SHA384_LEN) return -1;
    if (info_len > 512) return -1;
    uint8_t block[SHA384_LEN + 512 + 1];
    uint8_t t[SHA384_LEN];
    size_t done = 0;
    uint8_t counter = 1;
    size_t t_len = 0;

    while (done < out_len) {
        size_t n = 0;
        if (t_len) {
            memcpy(block, t, t_len);
            n = t_len;
        }
        if (info_len) {
            memcpy(block + n, info, info_len);
            n += info_len;
        }
        block[n++] = counter;
        sler_hmac_sha384(prk, SHA384_LEN, block, n, t);
        t_len = SHA384_LEN;
        size_t take = out_len - done < SHA384_LEN ? out_len - done : SHA384_LEN;
        memcpy(out + done, t, take);
        done += take;
        counter++;
    }
    return 0;
}
