#ifndef SLER_TLS13_KEYS_H
#define SLER_TLS13_KEYS_H

/* TLS 1.3 key schedule (RFC 8446 section 7.1) over HKDF-SHA-256.
 *
 * Everything in a 1.3 handshake -- the handshake keys, the application keys, the Finished MAC, the
 * exporter and resumption secrets -- is HKDF-Extract plus HKDF-Expand with the label structure
 * below. Getting the label encoding wrong produces secrets that look like random bytes and fail
 * every handshake, which is why RFC 8448's published intermediates are the test.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* HKDF-Expand-Label(secret, label, context, out_len). The "tls13 " prefix is added here; callers
 * pass the bare label ("c hs traffic", "key", "iv", "finished", "derived"). Returns 0 on success. */
int sler_tls13_expand_label(const uint8_t *secret, const char *label,
                            const uint8_t *context, size_t ctx_len,
                            uint8_t *out, size_t out_len);

/* Derive-Secret(secret, label, transcript_hash) == HKDF-Expand-Label(..., 32). */
int sler_tls13_derive_secret(const uint8_t secret[32], const char *label,
                             const uint8_t transcript_hash[32], uint8_t out[32]);

/* The Finished key: HKDF-Expand-Label(secret, "finished", "", 32). */
void sler_tls13_finished_key(const uint8_t base_secret[32], uint8_t out[32]);

/* key = Expand-Label(secret, "key", "", key_len); iv = Expand-Label(secret, "iv", "", iv_len). */
int sler_tls13_traffic_keys(const uint8_t secret[32], size_t key_len, size_t iv_len,
                            uint8_t *key, uint8_t *iv);

#ifdef __cplusplus
}
#endif

#endif
