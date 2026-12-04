/* HKDF (RFC 5869): extract-then-expand over HMAC-SHA-256.
 *
 * TLS 1.3 derives every traffic secret through this, so it is the first piece of the protocol stack
 * and the one with explicit published test vectors (RFC 5869 appendix A, cases 1-3).
 */

#include "sler_hkdf.h"

#include <string.h>

#include "sler_hash.h"

void sler_hkdf_extract(uint8_t out[32], const uint8_t *salt, size_t salt_len,
                       const uint8_t *ikm, size_t ikm_len) {
    uint8_t zero_salt[32] = {0};
    if (!salt || salt_len == 0) {
        salt = zero_salt;
        salt_len = sizeof zero_salt;
    }
    sler_hmac_sha256(salt, salt_len, ikm, ikm_len, out);
}

int sler_hkdf_expand(uint8_t *out, size_t out_len, const uint8_t prk[32],
                     const uint8_t *info, size_t info_len) {
    if (out_len > 255 * 32) return -1;

    uint8_t t[32];
    size_t t_len = 0;
    size_t written = 0;
    uint8_t counter = 1;

    while (written < out_len) {
        uint8_t block[32 + 255 + 1];
        size_t n = 0;
        if (t_len) {
            memcpy(block, t, t_len);
            n = t_len;
        }
        if (info_len > 0) {
            if (info_len > 255) return -1;
            memcpy(block + n, info, info_len);
            n += info_len;
        }
        block[n++] = counter;

        sler_hmac_sha256(prk, 32, block, n, t);
        t_len = 32;

        size_t take = out_len - written < 32 ? out_len - written : 32;
        memcpy(out + written, t, take);
        written += take;
        counter++;
    }
    return 0;
}

int sler_hkdf(uint8_t *out, size_t out_len, const uint8_t *salt, size_t salt_len,
              const uint8_t *ikm, size_t ikm_len, const uint8_t *info, size_t info_len) {
    uint8_t prk[32];
    sler_hkdf_extract(prk, salt, salt_len, ikm, ikm_len);
    return sler_hkdf_expand(out, out_len, prk, info, info_len);
}
