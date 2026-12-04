/* TLS 1.2 PRF (RFC 5246 section 5): PRF(secret, label, seed) = P_SHA256(secret, label || seed).
 *
 *   P_hash(secret, seed) = HMAC(secret, A(1) || seed) || HMAC(secret, A(2) || seed) || ...
 *   A(0) = seed,  A(i) = HMAC(secret, A(i-1))
 *
 * The label goes in as raw ASCII, with no length byte and no terminator. Iterations are chained from
 * the previous A(i) rather than recomputed, so an 88-byte key block costs four HMACs, not seven.
 */

#include "sler_tls12.h"
#include "sler_hash.h"

#include <string.h>

#define PRF_LABEL_MAX 64

int sler_tls12_prf_h(const uint8_t *secret, size_t secret_len,
                     const char *label,
                     const uint8_t *seed, size_t seed_len,
                     uint8_t *out, size_t out_len, int hash384) {
    if (!secret || !label || !out) return -1;
    if (seed_len && !seed) return -1;

    /* RFC 5289: the AES-256-GCM suites are *_SHA384, so their PRF and Finished hash are SHA-384. Using
     * SHA-256 there gives a key schedule that is internally consistent and wrong for the peer. */
    const size_t PRF_HASH_LEN = hash384 ? 48 : 32;
    size_t label_len = strlen(label);
    if (label_len > PRF_LABEL_MAX) return -1;

    /* A(i) and the HMAC input buffer: A(i) (32) + the label||seed string. RFC 5246 defines the PRF as
     * P_hash(secret, label || seed): the label is part of the seed from the very first HMAC, including
     * A(1) = HMAC(secret, label || seed). Hashing the bare seed here produces a self-consistent PRF
     * that no server agrees with. */
    uint8_t a[PRF_HASH_LEN];
    uint8_t full[PRF_LABEL_MAX + 512];
    uint8_t msg[PRF_HASH_LEN + PRF_LABEL_MAX + 512];
    if (label_len + seed_len > sizeof full) return -4;

    memcpy(full, label, label_len);
    if (seed_len) memcpy(full + label_len, seed, seed_len);
    size_t full_len = label_len + seed_len;

    /* A(1) = HMAC(secret, label || seed) */
    if (hash384) sler_hmac_sha384(secret, secret_len, full, full_len, a);
    else sler_hmac_sha256(secret, secret_len, full, full_len, a);

    size_t done = 0;
    while (done < out_len) {
        /* out += HMAC(secret, A(i) || label || seed) */
        memcpy(msg, a, PRF_HASH_LEN);
        memcpy(msg + PRF_HASH_LEN, full, full_len);
        size_t pos = PRF_HASH_LEN + full_len;

        uint8_t block[PRF_HASH_LEN];
        if (hash384) sler_hmac_sha384(secret, secret_len, msg, pos, block);
        else sler_hmac_sha256(secret, secret_len, msg, pos, block);

        size_t take = out_len - done;
        if (take > PRF_HASH_LEN) take = PRF_HASH_LEN;
        memcpy(out + done, block, take);
        done += take;

        if (done >= out_len) break;

        /* A(i+1) = HMAC(secret, A(i)) */
        if (hash384) sler_hmac_sha384(secret, secret_len, a, PRF_HASH_LEN, a);
        else sler_hmac_sha256(secret, secret_len, a, PRF_HASH_LEN, a);
    }

    return 0;
}

int sler_tls12_prf(const uint8_t *secret, size_t secret_len,
                   const char *label,
                   const uint8_t *seed, size_t seed_len,
                   uint8_t *out, size_t out_len) {
    return sler_tls12_prf_h(secret, secret_len, label, seed, seed_len, out, out_len, 0);
}
