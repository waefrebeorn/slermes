#include "sler_tls13_record.h"

#include <string.h>

#include "sler_aes.h"
#include "sler_chacha.h"

/* The record layer supports every suite the handshake can negotiate:
 *   0x1301  TLS_AES_128_GCM_SHA256          AES-128-GCM, 16-byte key
 *   0x1302  TLS_AES_256_GCM_SHA384          AES-256-GCM, 32-byte key
 *   0x1303  TLS_CHACHA20_POLY1305_SHA256    ChaCha20-Poly1305, 32-byte key
 * The hash is not used here at all -- by the time a record is sealed, the keys already encode it. */

void sler_tls13_nonce(const uint8_t iv[12], uint64_t seq, uint8_t nonce[12]) {
    memcpy(nonce, iv, 12);
    for (int i = 0; i < 8; i++) nonce[4 + i] ^= (uint8_t)(seq >> (56 - 8 * i));
}

static int aead_seal(uint16_t suite, const uint8_t *key, size_t key_len, const uint8_t nonce[12],
                     const uint8_t *aad, size_t aad_len,
                     const uint8_t *pt, size_t len, uint8_t *ct, uint8_t tag[16]) {
    if (suite == 0x1303) {
        if (key_len != 32) return -1;
        return sler_chacha20_poly1305_seal(key, nonce, aad, aad_len, pt, len, ct, tag);
    }
    if (suite == 0x1301 || suite == 0x1302) {
        if (key_len != 16 && key_len != 32) return -1;
        sler_aes a;
        sler_aes_init(&a, key, key_len);
        sler_aes_gcm_encrypt(&a, nonce, aad, aad_len, pt, len, ct, tag);
        return 0;
    }
    return -1;
}

static int aead_open(uint16_t suite, const uint8_t *key, size_t key_len, const uint8_t nonce[12],
                     const uint8_t *aad, size_t aad_len,
                     const uint8_t *ct, size_t len, const uint8_t tag[16], uint8_t *pt) {
    if (suite == 0x1303) {
        if (key_len != 32) return -1;
        return sler_chacha20_poly1305_open(key, nonce, aad, aad_len, ct, len, pt, tag);
    }
    if (suite == 0x1301 || suite == 0x1302) {
        if (key_len != 16 && key_len != 32) return -1;
        sler_aes a;
        sler_aes_init(&a, key, key_len);
        return sler_aes_gcm_decrypt(&a, nonce, aad, aad_len, ct, len, tag, pt);
    }
    return -1;
}

static size_t suite_key_len(uint16_t suite) {
    switch (suite) {
    case 0x1301: return 16;
    case 0x1302: return 32;
    case 0x1303: return 32;
    default: return 0;
    }
}

int sler_tls13_seal_record_k(uint16_t suite, const uint8_t *key, const uint8_t *iv, uint64_t seq,
                             uint8_t content_type, const uint8_t *plain, size_t len,
                             uint8_t *out, size_t cap, size_t *out_len) {
    if (!key || !iv || !out || !out_len) return -1;
    if (len && !plain) return -1;
    if (cap < len + 5 + 16 + 1) return -1;

    uint8_t inner[16384 + 1];
    if (len + 1 > sizeof inner) return -1;
    if (len) memcpy(inner, plain, len);
    inner[len] = content_type;

    size_t ct_len = len + 1 + 16;
    out[0] = 0x17;              /* the outer type is always application_data */
    out[1] = 0x03;
    out[2] = 0x03;
    out[3] = (uint8_t)(ct_len >> 8);
    out[4] = (uint8_t)(ct_len & 0xff);

    uint8_t nonce[12];
    sler_tls13_nonce(iv, seq, nonce);

    if (aead_seal(suite, key, suite_key_len(suite), nonce, out, 5, inner, len + 1, out + 5,
                  out + 5 + len + 1) != 0)
        return -1;
    *out_len = 5 + ct_len;
    return 0;
}

int sler_tls13_open_record_k(uint16_t suite, const uint8_t *key, const uint8_t *iv, uint64_t seq,
                             const uint8_t *rec, size_t rec_len,
                             uint8_t *content_type, uint8_t *plain, size_t cap, size_t *plain_len) {
    if (!key || !iv || !rec || !content_type || !plain_len) return -1;
    if (rec_len < 5 + 16 + 1) return -1;
    if (rec[0] != 0x17 || rec[1] != 0x03) return -1;

    size_t ct_len = ((size_t)rec[3] << 8) | rec[4];
    if (ct_len + 5 != rec_len) return -1;
    if (ct_len < 16 + 1) return -1;

    size_t inner_len = ct_len - 16;
    if (inner_len > 16384 + 1) return -1;

    uint8_t nonce[12];
    sler_tls13_nonce(iv, seq, nonce);

    uint8_t inner[16384 + 1];
    if (aead_open(suite, key, suite_key_len(suite), nonce, rec, 5, rec + 5, inner_len,
                  rec + 5 + inner_len, inner) != 0)
        return -1;

    uint8_t type = inner[inner_len - 1];
    size_t payload = inner_len - 1;
    if (payload > cap) return -1;

    if (payload) memcpy(plain, inner, payload);
    *content_type = type;
    *plain_len = payload;
    return 0;
}

int sler_tls13_seal_record(const uint8_t key[16], const uint8_t iv[12], uint64_t seq,
                           uint8_t content_type, const uint8_t *plain, size_t len,
                           uint8_t *out, size_t cap, size_t *out_len) {
    return sler_tls13_seal_record_k(0x1301, key, iv, seq, content_type, plain, len, out, cap, out_len);
}

int sler_tls13_open_record(const uint8_t key[16], const uint8_t iv[12], uint64_t seq,
                           const uint8_t *rec, size_t rec_len,
                           uint8_t *content_type, uint8_t *plain, size_t cap, size_t *plain_len) {
    return sler_tls13_open_record_k(0x1301, key, iv, seq, rec, rec_len, content_type, plain, cap,
                                    plain_len);
}
