#ifndef SLER_TLS13_SUITE_H
#define SLER_TLS13_SUITE_H

/* The parts of a TLS 1.3 cipher suite that change the protocol rather than just the cipher.
 *
 * A suite is AEAD + hash, and the hash drives the transcript and the whole key schedule: its output
 * length sets every secret's size, and the labels are expanded with it. TLS_AES_128_GCM_SHA256 and
 * TLS_AES_256_GCM_SHA384 differ in both the hash and the key length, so the driver needs a table
 * rather than a constant.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t id;
    const char *name;
    size_t hash_len;
    size_t key_len;
    void (*hash)(const void *data, size_t len, uint8_t *out);
    void (*extract)(uint8_t *out, const uint8_t *salt, size_t salt_len,
                    const uint8_t *ikm, size_t ikm_len);
    int (*expand)(uint8_t *out, size_t out_len, const uint8_t *prk,
                  const uint8_t *info, size_t info_len);
} sler_tls13_suite;

/* NULL when the suite is not one this client speaks. */
const sler_tls13_suite *sler_tls13_suite_for(uint16_t id);

/* HKDF-Expand-Label with this suite's hash, and Derive-Secret on top of it. */
int sler_tls13_expand_label_s(const sler_tls13_suite *s, const uint8_t *secret, const char *label,
                              const uint8_t *context, size_t ctx_len,
                              uint8_t *out, size_t out_len);

int sler_tls13_derive_secret_s(const sler_tls13_suite *s, const uint8_t *secret, const char *label,
                               const uint8_t *transcript_hash, size_t th_len,
                               uint8_t *out, size_t out_len);

/* key = Expand-Label(secret, "key", "", key_len); iv = Expand-Label(secret, "iv", "", 12) */
int sler_tls13_traffic_keys_s(const sler_tls13_suite *s, const uint8_t *secret,
                              uint8_t *key, uint8_t *iv);

#ifdef __cplusplus
}
#endif

#endif
