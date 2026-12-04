#ifndef SLER_HKDF_H
#define SLER_HKDF_H

/* HKDF over HMAC-SHA-256 (RFC 5869). TLS 1.3's key schedule is HKDF-Extract and HKDF-Expand with a
 * labelled info string, so these two functions are the whole of it. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void sler_hkdf_extract(uint8_t out[32], const uint8_t *salt, size_t salt_len,
                       const uint8_t *ikm, size_t ikm_len);

/* Returns 0 on success, -1 when out_len exceeds the 255*HashLen limit. */
int sler_hkdf_expand(uint8_t *out, size_t out_len, const uint8_t prk[32],
                     const uint8_t *info, size_t info_len);

/* The same two operations with SHA-384, for the TLS_AES_256_GCM_SHA384 suite. */
void sler_hkdf_extract_sha384(uint8_t out[48], const uint8_t *salt, size_t salt_len,
                              const uint8_t *ikm, size_t ikm_len);
int sler_hkdf_expand_sha384(uint8_t *out, size_t out_len, const uint8_t prk[48],
                            const uint8_t *info, size_t info_len);

int sler_hkdf(uint8_t *out, size_t out_len, const uint8_t *salt, size_t salt_len,
              const uint8_t *ikm, size_t ikm_len, const uint8_t *info, size_t info_len);

#ifdef __cplusplus
}
#endif

#endif
