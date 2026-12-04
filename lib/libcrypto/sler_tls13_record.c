#include "sler_tls13_record.h"

#include <string.h>

#include "sler_aes.h"

/* The trace's records are TLS_AES_128_GCM_SHA256, which is also the suite a client offers first, so
 * the record layer is built on GCM. The ChaCha20-Poly1305 variant is the same shape with the other
 * AEAD; nothing selects it yet, so it is not wired into this file. */

void sler_tls13_nonce(const uint8_t iv[12], uint64_t seq, uint8_t nonce[12]) {
    memcpy(nonce, iv, 12);
    for (int i = 0; i < 8; i++) nonce[4 + i] ^= (uint8_t)(seq >> (56 - 8 * i));
}

int sler_tls13_seal_record(const uint8_t key[16], const uint8_t iv[12], uint64_t seq,
                           uint8_t content_type, const uint8_t *plain, size_t len,
                           uint8_t *out, size_t cap, size_t *out_len) {
    if (!key || !iv || !out || !out_len) return -1;
    if (len && !plain) return -1;
    if (cap < len + 5 + 16 + 1) return -1;

    uint8_t inner[16384 + 1];
    if (len + 1 > sizeof inner) return -1;
    if (len) memcpy(inner, plain, len);
    inner[len] = content_type;

    out[0] = 0x17;              /* outer type is always application_data */
    out[1] = 0x03;
    out[2] = 0x03;
    size_t ct_len = len + 1 + 16;
    out[3] = (uint8_t)(ct_len >> 8);
    out[4] = (uint8_t)(ct_len & 0xff);

    uint8_t nonce[12];
    sler_tls13_nonce(iv, seq, nonce);

    sler_aes a;
    sler_aes_init(&a, key, 16);
    sler_aes_gcm_encrypt(&a, nonce, out, 5, inner, len + 1, out + 5, out + 5 + len + 1);
    *out_len = 5 + ct_len;
    return 0;
}

int sler_tls13_open_record(const uint8_t key[16], const uint8_t iv[12], uint64_t seq,
                           const uint8_t *rec, size_t rec_len,
                           uint8_t *content_type, uint8_t *plain, size_t cap, size_t *plain_len) {
    if (!key || !iv || !rec || !content_type || !plain_len) return -1;
    if (rec_len < 5 + 16 + 1) return -1;
    if (rec[0] != 0x17 || rec[1] != 0x03) return -1;

    size_t ct_len = ((size_t)rec[3] << 8) | rec[4];
    if (ct_len + 5 != rec_len) return -1;
    if (ct_len < 16 + 1) return -1;

    uint8_t nonce[12];
    sler_tls13_nonce(iv, seq, nonce);

    uint8_t inner[16384 + 1];
    if (ct_len - 16 > sizeof inner) return -1;

    /* The tag is the last 16 bytes of the record and is verified before any plaintext is produced,
     * so a forged record leaves `inner` untouched. */
    sler_aes a;
    sler_aes_init(&a, key, 16);
    if (sler_aes_gcm_decrypt(&a, nonce, rec, 5, rec + 5, ct_len - 16, rec + 5 + ct_len - 16, inner) != 0)
        return -1;

    size_t inner_len = ct_len - 16;
    uint8_t type = inner[inner_len - 1];
    size_t payload = inner_len - 1;
    if (payload > cap) return -1;

    if (payload) memcpy(plain, inner, payload);
    *content_type = type;
    *plain_len = payload;
    return 0;
}
