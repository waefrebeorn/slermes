#include "sler_tls13_serverhello.h"

#include <string.h>

typedef struct {
    const uint8_t *p;
    size_t len;
    size_t at;
    int bad;
} rbuf;

static const uint8_t *take(rbuf *r, size_t n) {
    if (r->bad || r->at + n > r->len) {
        r->bad = 1;
        return NULL;
    }
    const uint8_t *q = r->p + r->at;
    r->at += n;
    return q;
}

static uint16_t take_u16(rbuf *r) {
    const uint8_t *q = take(r, 2);
    if (!q) return 0;
    return (uint16_t)(((uint16_t)q[0] << 8) | q[1]);
}

static uint8_t take_u8(rbuf *r) {
    const uint8_t *q = take(r, 1);
    return q ? q[0] : 0;
}

int sler_tls13_parse_serverhello(const uint8_t *msg, size_t len, sler_tls13_serverhello *out) {
    if (!msg || !out) return -1;
    if (len < 4 + 2 + 32 + 1 + 2 + 1 + 2) return -1;

    rbuf r = {msg, len, 0, 0};

    if (take_u8(&r) != 2) return -1;               /* HandshakeType server_hello */
    size_t body = ((size_t)take_u8(&r) << 16) | ((size_t)take_u8(&r) << 8) | take_u8(&r);
    if (r.bad || body + 4 != len) return -1;

    memset(out, 0, sizeof *out);

    if (take_u16(&r) != 0x0303) return -1;         /* legacy_version must be 1.2 */

    const uint8_t *random = take(&r, 32);
    if (!random) return -1;
    memcpy(out->random, random, 32);
    out->is_hello_retry_request = memcmp(out->random, SLER_TLS13_HRR_RANDOM, 32) == 0;

    uint8_t sid_len = take_u8(&r);
    if (sid_len > 32) return -1;                   /* echoed legacy session id */
    const uint8_t *sid = take(&r, sid_len);
    if (!sid && sid_len) return -1;
    if (sid_len) memcpy(out->session_id, sid, sid_len);
    out->session_id_len = sid_len;

    out->cipher_suite = take_u16(&r);
    if (take_u8(&r) != 0) return -1;               /* legacy_compression_method must be 0 */

    size_t exts_len = take_u16(&r);
    if (r.bad) return -1;
    if (r.at + exts_len != len) return -1;         /* extensions must end exactly at the message end */

    size_t exts_end = r.at + exts_len;
    int saw_key_share = 0;
    int saw_version = 0;

    while (r.at < exts_end) {
        uint16_t type = take_u16(&r);
        uint16_t elen = take_u16(&r);
        if (r.bad) return -1;
        if (r.at + elen > exts_end) return -1;
        const uint8_t *val = take(&r, elen);
        if (!val && elen) return -1;
        if (saw_key_share && type == 51) return -1; /* duplicate extensions are forbidden */
        if (saw_version && type == 43) return -1;

        if (type == 51) {                          /* key_share */
            rbuf k = {val, elen, 0, 0};
            out->key_share_group = take_u16(&k);
            size_t klen = take_u16(&k);
            if (k.bad || klen > sizeof out->key_share) return -1;
            const uint8_t *key = take(&k, klen);
            if (!key) return -1;
            if (k.at != k.len) return -1;          /* ServerHello carries exactly one share */
            memcpy(out->key_share, key, klen);
            out->key_share_len = klen;
            saw_key_share = 1;
        } else if (type == 43) {                   /* supported_versions */
            if (elen != 2) return -1;
            out->supported_version = (uint16_t)(((uint16_t)val[0] << 8) | val[1]);
            saw_version = 1;
        } else if (type == 41) {                   /* pre_shared_key: we offered no PSK */
            return -1;
        }
    }

    if (r.at != exts_end) return -1;
    if (!saw_version || out->supported_version != 0x0304) return -1;
    if (!saw_key_share) return -1;
    return 0;
}
