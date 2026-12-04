#include "sler_tls13_keys.h"

#include <string.h>

#include "sler_hkdf.h"

/* HkdfLabel from RFC 8446 section 7.1:
 *
 *   struct {
 *       uint16 length;
 *       opaque label<7..255> = "tls13 " + Label;
 *       opaque context<0..255>;
 *   } HkdfLabel;
 *
 * The label length includes the six-byte "tls13 " prefix, and the context is the transcript hash in
 * every use except the traffic key and IV, where it is empty. */
int sler_tls13_expand_label(const uint8_t *secret, const char *label,
                            const uint8_t *context, size_t ctx_len,
                            uint8_t *out, size_t out_len) {
    if (!secret || !label || !out) return -1;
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

    return sler_hkdf_expand(out, out_len, secret, info, n);
}

int sler_tls13_derive_secret(const uint8_t secret[32], const char *label,
                             const uint8_t transcript_hash[32], uint8_t out[32]) {
    return sler_tls13_expand_label(secret, label, transcript_hash, 32, out, 32);
}

void sler_tls13_finished_key(const uint8_t base_secret[32], uint8_t out[32]) {
    sler_tls13_expand_label(base_secret, "finished", NULL, 0, out, 32);
}

int sler_tls13_traffic_keys(const uint8_t secret[32], size_t key_len, size_t iv_len,
                            uint8_t *key, uint8_t *iv) {
    if (sler_tls13_expand_label(secret, "key", NULL, 0, key, key_len) != 0) return -1;
    return sler_tls13_expand_label(secret, "iv", NULL, 0, iv, iv_len);
}
