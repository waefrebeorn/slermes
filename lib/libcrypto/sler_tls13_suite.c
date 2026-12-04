#include "sler_tls13_suite.h"

#include <string.h>

#include "sler_hash.h"
#include "sler_hkdf.h"

static const sler_tls13_suite SUITE_1301 = {
    0x1301, "TLS_AES_128_GCM_SHA256", 32, 16, sler_sha256, sler_hkdf_extract, sler_hkdf_expand,
};

static const sler_tls13_suite SUITE_1302 = {
    0x1302, "TLS_AES_256_GCM_SHA384", 48, 32, sler_sha384, sler_hkdf_extract_sha384,
    sler_hkdf_expand_sha384,
};

/* TLS_CHACHA20_POLY1305_SHA256 shares the SHA-256 schedule with 1301; only the AEAD differs, and the
 * record layer picks that by suite id. */
static const sler_tls13_suite SUITE_1303 = {
    0x1303, "TLS_CHACHA20_POLY1305_SHA256", 32, 32, sler_sha256, sler_hkdf_extract, sler_hkdf_expand,
};

const sler_tls13_suite *sler_tls13_suite_for(uint16_t id) {
    switch (id) {
    case 0x1301: return &SUITE_1301;
    case 0x1302: return &SUITE_1302;
    case 0x1303: return &SUITE_1303;
    default: return NULL;
    }
}

int sler_tls13_expand_label_s(const sler_tls13_suite *s, const uint8_t *secret, const char *label,
                              const uint8_t *context, size_t ctx_len,
                              uint8_t *out, size_t out_len) {
    if (!s || !secret || !label || !out) return -1;
    if (ctx_len > 255) return -1;

    size_t label_len = strlen(label);
    if (label_len > 249) return -1;

    uint8_t info[2 + 1 + 6 + 249 + 1 + 255];
    size_t n = 0;
    info[n++] = (uint8_t)(out_len >> 8);
    info[n++] = (uint8_t)(out_len & 0xff);
    info[n++] = (uint8_t)(6 + label_len);
    memcpy(info + n, "tls13 ", 6);
    n += 6;
    memcpy(info + n, label, label_len);
    n += label_len;
    info[n++] = (uint8_t)ctx_len;
    if (ctx_len) {
        memcpy(info + n, context, ctx_len);
        n += ctx_len;
    }
    return s->expand(out, out_len, secret, info, n);
}

int sler_tls13_derive_secret_s(const sler_tls13_suite *s, const uint8_t *secret, const char *label,
                               const uint8_t *transcript_hash, size_t th_len,
                               uint8_t *out, size_t out_len) {
    if (!s) return -1;
    if (th_len != s->hash_len || out_len != s->hash_len) return -1;
    /* An empty transcript is the hash of the empty string, which is what a zero context means here:
     * callers that have no transcript pass the empty-string hash explicitly. */
    return sler_tls13_expand_label_s(s, secret, label, transcript_hash, th_len, out, out_len);
}

int sler_tls13_traffic_keys_s(const sler_tls13_suite *s, const uint8_t *secret,
                              uint8_t *key, uint8_t *iv) {
    if (!s) return -1;
    if (sler_tls13_expand_label_s(s, secret, "key", NULL, 0, key, s->key_len) != 0) return -1;
    return sler_tls13_expand_label_s(s, secret, "iv", NULL, 0, iv, 12);
}
