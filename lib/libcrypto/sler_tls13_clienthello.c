#include "sler_tls13_clienthello.h"

#include <string.h>

/* A writer that cannot run past its end. Every append goes through these three, so the length fields
 * written into the message are computed from the same numbers that were actually written -- the
 * classic bug here is a header length that disagrees with the body by a byte. */
typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t len;
    int overflow;
} wbuf;

static void put_bytes(wbuf *w, const void *p, size_t n) {
    if (w->overflow || w->len + n > w->cap) {
        w->overflow = 1;
        return;
    }
    if (n) memcpy(w->buf + w->len, p, n);
    w->len += n;
}

static void put_u8(wbuf *w, uint8_t v) { put_bytes(w, &v, 1); }

static void put_u16(wbuf *w, uint16_t v) {
    uint8_t b[2] = {(uint8_t)(v >> 8), (uint8_t)(v & 0xff)};
    put_bytes(w, b, 2);
}

/* Write a length placeholder, then patch it once the body length is known. */
static size_t put_len16(wbuf *w) {
    size_t at = w->len;
    put_u16(w, 0);
    return at;
}

static void patch_len16(wbuf *w, size_t at) {
    if (w->overflow || at + 2 > w->cap) {
        w->overflow = 1;
        return;
    }
    size_t body = w->len - at - 2;
    w->buf[at] = (uint8_t)(body >> 8);
    w->buf[at + 1] = (uint8_t)(body & 0xff);
}

static size_t put_len8(wbuf *w) {
    size_t at = w->len;
    put_u8(w, 0);
    return at;
}

static void patch_len8(wbuf *w, size_t at) {
    if (w->overflow || at + 1 > w->cap) {
        w->overflow = 1;
        return;
    }
    w->buf[at] = (uint8_t)(w->len - at - 1);
}

static size_t put_len24(wbuf *w) {
    size_t at = w->len;
    put_u8(w, 0);
    put_u8(w, 0);
    put_u8(w, 0);
    return at;
}

static void patch_len24(wbuf *w, size_t at) {
    if (w->overflow || at + 3 > w->cap) {
        w->overflow = 1;
        return;
    }
    size_t body = w->len - at - 3;
    w->buf[at] = (uint8_t)(body >> 16);
    w->buf[at + 1] = (uint8_t)(body >> 8);
    w->buf[at + 2] = (uint8_t)(body & 0xff);
}

static void ext_begin(wbuf *w, uint16_t type) {
    put_u16(w, type);
    /* the length goes here; the caller patches it with patch_len16 */
    put_u16(w, 0);
}

int sler_tls13_build_clienthello(const sler_tls13_clienthello *ch,
                                 uint8_t *out, size_t cap, size_t *out_len) {
    if (!ch || !out || !out_len) return -1;
    if (ch->session_id_len > 32) return -1;
    if (ch->session_id_len && !ch->session_id) return -1;

    wbuf w = {out, cap, 0, 0};

    /* Handshake header: type 1, 24-bit length patched below. */
    put_u8(&w, 1);
    size_t hs_len = put_len24(&w);

    put_u16(&w, 0x0303);                    /* legacy_version: TLS 1.2, as 1.3 requires */

    uint8_t random[32];
    memcpy(random, ch->random, 32);
    /* The last eight bytes are the downgrade sentinel. A client that speaks 1.3 must not send the
     * TLS 1.2 markers, so clearing them here is what stops a server from thinking it may downgrade. */
    if (memcmp(random + 24, "DOWNGRD\x01", 8) == 0 || memcmp(random + 24, "DOWNGRD\x00", 8) == 0) {
        memset(random + 24, 0, 8);
    }
    put_bytes(&w, random, 32);

    size_t sid_len = put_len8(&w);
    if (ch->session_id_len) put_bytes(&w, ch->session_id, ch->session_id_len);
    patch_len8(&w, sid_len);

    /* Cipher suites, most preferred first: AES-128-GCM, ChaCha20-Poly1305, AES-256-GCM -- then the
     * TLS 1.2 ECDHE suites. A server that only speaks 1.2 picks from this same list; without them it
     * has nothing to choose and answers with a handshake_failure alert, which is exactly what
     * registry.npmjs.org did before these four were added. */
    size_t cs = put_len16(&w);
    put_u16(&w, 0x1301);                    /* TLS_AES_128_GCM_SHA256 */
    put_u16(&w, 0x1303);                    /* TLS_CHACHA20_POLY1305_SHA256 */
    put_u16(&w, 0x1302);                    /* TLS_AES_256_GCM_SHA384 */
    put_u16(&w, 0xCCA9);                    /* TLS 1.2: ECDHE-ECDSA-CHACHA20-POLY1305 */
    put_u16(&w, 0xCCA8);                    /* TLS 1.2: ECDHE-RSA-CHACHA20-POLY1305   */
    put_u16(&w, 0xC02B);                    /* TLS 1.2: ECDHE-ECDSA-AES128-GCM-SHA256 */
    put_u16(&w, 0xC02F);                    /* TLS 1.2: ECDHE-RSA-AES128-GCM-SHA256   */
    put_u16(&w, 0xC02C);                    /* TLS 1.2: ECDHE-ECDSA-AES256-GCM-SHA384 */
    put_u16(&w, 0xC030);                    /* TLS 1.2: ECDHE-RSA-AES256-GCM-SHA384   */
    patch_len16(&w, cs);

    size_t comp = put_len8(&w);
    put_u8(&w, 0);                          /* null compression, mandatory in 1.3 */
    patch_len8(&w, comp);

    size_t exts = put_len16(&w);

    /* server_name (0) */
    if (ch->sni && ch->sni[0]) {
        size_t name_len = strlen(ch->sni);
        if (name_len > 0xffff) return -1;
        ext_begin(&w, 0x0000);
        size_t ext = w.len - 2;
        size_t list = put_len16(&w);
        put_u8(&w, 0);                      /* name_type: host_name */
        size_t name = put_len16(&w);
        put_bytes(&w, ch->sni, name_len);
        patch_len16(&w, name);
        patch_len16(&w, list);
        patch_len16(&w, ext);
    }

    /* renegotiation_info (0xff01), empty: harmless to a 1.3 server, expected by some older ones */
    ext_begin(&w, 0xff01);
    {
        size_t ri_ext = w.len - 2;
        put_u8(&w, 0);
        patch_len16(&w, ri_ext);
    }

    /* supported_groups (10) */
    ext_begin(&w, 0x000a);
    size_t groups_ext = w.len - 2;
    size_t groups = put_len16(&w);
    put_u16(&w, 0x001d);                    /* x25519 */
    put_u16(&w, 0x0017);                    /* secp256r1 */
    put_u16(&w, 0x0018);                    /* secp384r1 */
    put_u16(&w, 0x0019);                    /* secp521r1 */
    put_u16(&w, 0x0100);                    /* ffdhe2048 */
    put_u16(&w, 0x0101);
    put_u16(&w, 0x0102);
    put_u16(&w, 0x0103);
    put_u16(&w, 0x0104);                    /* ffdhe8192 */
    patch_len16(&w, groups);
    patch_len16(&w, groups_ext);

    /* session_ticket (35), empty */
    ext_begin(&w, 0x0023);
    patch_len16(&w, w.len - 2);

    /* key_share (51) with one x25519 share */
    ext_begin(&w, 0x0033);
    size_t ks_ext = w.len - 2;
    size_t shares = put_len16(&w);
    put_u16(&w, 0x001d);
    size_t share = put_len16(&w);
    put_bytes(&w, ch->x25519_public, 32);
    patch_len16(&w, share);
    patch_len16(&w, shares);
    patch_len16(&w, ks_ext);

    /* supported_versions (43), most preferred first. TLS 1.2 has to be listed as well: a 1.2-only
     * server reads this extension and, finding only 0x0304, answers with alert 70 (protocol_version)
     * -- which is precisely what registry.npmjs.org did before 0x0303 was added. Now that the cipher
     * list carries 1.2 suites, claiming 1.2 here is the truth. */
    ext_begin(&w, 0x002b);
    size_t sv_ext = w.len - 2;
    size_t versions = put_len8(&w);
    put_u16(&w, 0x0304);
    put_u16(&w, 0x0303);
    patch_len8(&w, versions);
    patch_len16(&w, sv_ext);

    /* signature_algorithms (13) */
    ext_begin(&w, 0x000d);
    size_t sa_ext = w.len - 2;
    size_t algs = put_len16(&w);
    static const uint16_t sig_algs[] = {0x0403, 0x0503, 0x0603, 0x0203, 0x0804, 0x0805, 0x0806,
                                        0x0401, 0x0501, 0x0601, 0x0201, 0x0402, 0x0502, 0x0602,
                                        0x0202};
    for (size_t i = 0; i < sizeof sig_algs / sizeof sig_algs[0]; i++) put_u16(&w, sig_algs[i]);
    patch_len16(&w, algs);
    patch_len16(&w, sa_ext);

    /* psk_key_exchange_modes (45): psk_dhe_ke only */
    ext_begin(&w, 0x002d);
    size_t pk_ext = w.len - 2;
    size_t modes = put_len8(&w);
    put_u8(&w, 1);
    patch_len8(&w, modes);
    patch_len16(&w, pk_ext);

    /* record_size_limit (28): 16385, the largest TLS 1.3 plaintext plus the inner type byte */
    ext_begin(&w, 0x001c);
    {
        size_t rsl_ext = w.len - 2;
        put_u16(&w, 0x4001);
        patch_len16(&w, rsl_ext);
    }

    patch_len16(&w, exts);
    patch_len24(&w, hs_len);

    if (w.overflow) return -1;
    *out_len = w.len;
    return 0;
}
