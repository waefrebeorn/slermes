/* ChaCha20-Poly1305 (RFC 8439).
 *
 * Why this exists next to AES-GCM: TLS 1.3 offers both, and a client that can only do one of them
 * fails against roughly half the servers that prefer the other. AES-GCM also needs a fast AES to be
 * usable in software, while ChaCha20 is fast in plain C -- so this is the cipher that will actually
 * carry traffic on a machine without AES instructions.
 *
 * Poly1305 is implemented with 5 x 26-bit limbs. The masks that clamp r and the way the final
 * reduction is chosen with a branch-free mask are the parts that are easy to get subtly wrong, and
 * they are exactly what the RFC's own vectors check.
 */

#include "sler_chacha.h"

#include <string.h>

#define ROTL32(v, c) (((v) << (c)) | ((v) >> (32 - (c))))

static uint32_t load32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static void store32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/* ---------------------------------------------------------------- ChaCha20 */

static void quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b;
    *d ^= *a;
    *d = ROTL32(*d, 16);
    *c += *d;
    *b ^= *c;
    *b = ROTL32(*b, 12);
    *a += *b;
    *d ^= *a;
    *d = ROTL32(*d, 8);
    *c += *d;
    *b ^= *c;
    *b = ROTL32(*b, 7);
}

void sler_chacha20_block(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12],
                         uint8_t out[64]) {
    uint32_t state[16];
    state[0] = 0x61707865;
    state[1] = 0x3320646e;
    state[2] = 0x79622d32;
    state[3] = 0x6b206574;
    for (int i = 0; i < 8; i++) state[4 + i] = load32(key + 4 * i);
    state[12] = counter;
    state[13] = load32(nonce + 0);
    state[14] = load32(nonce + 4);
    state[15] = load32(nonce + 8);

    uint32_t x[16];
    memcpy(x, state, sizeof x);

    for (int i = 0; i < 10; i++) {
        quarter_round(&x[0], &x[4], &x[8], &x[12]);
        quarter_round(&x[1], &x[5], &x[9], &x[13]);
        quarter_round(&x[2], &x[6], &x[10], &x[14]);
        quarter_round(&x[3], &x[7], &x[11], &x[15]);
        quarter_round(&x[0], &x[5], &x[10], &x[15]);
        quarter_round(&x[1], &x[6], &x[11], &x[12]);
        quarter_round(&x[2], &x[7], &x[8], &x[13]);
        quarter_round(&x[3], &x[4], &x[9], &x[14]);
    }

    for (int i = 0; i < 16; i++) store32(out + 4 * i, x[i] + state[i]);
}

void sler_chacha20_xor(const uint8_t key[32], uint32_t counter, const uint8_t nonce[12],
                       const uint8_t *in, uint8_t *out, size_t len) {
    uint8_t block[64];
    size_t done = 0;
    while (done < len) {
        sler_chacha20_block(key, counter, nonce, block);
        size_t take = len - done < 64 ? len - done : 64;
        for (size_t i = 0; i < take; i++) out[done + i] = in[done + i] ^ block[i];
        done += take;
        counter++;
    }
}

/* ---------------------------------------------------------------- Poly1305 */

typedef struct {
    uint32_t r[5];
    uint32_t h[5];
    uint32_t pad[4];
    uint8_t  buf[16];       /* bytes not yet a full block */
    size_t   buf_len;
} poly1305_ctx;

static void poly1305_init(poly1305_ctx *st, const uint8_t key[32]) {
    st->r[0] = load32(key + 0) & 0x3ffffff;
    st->r[1] = (load32(key + 3) >> 2) & 0x3ffff03;
    st->r[2] = (load32(key + 6) >> 4) & 0x3ffc0ff;
    st->r[3] = (load32(key + 9) >> 6) & 0x3f03fff;
    st->r[4] = (load32(key + 12) >> 8) & 0x00fffff;
    for (int i = 0; i < 4; i++) st->pad[i] = load32(key + 16 + 4 * i);
    memset(st->h, 0, sizeof st->h);
    st->buf_len = 0;
}

/* One or more 16-byte blocks. hibit is 1<<24 for full blocks and 0 for a zero-padded tail, which is
 * how the final short block is distinguished from a block whose high bit happens to be clear. */
static void poly1305_blocks(poly1305_ctx *st, const uint8_t *m, size_t len, uint32_t hibit) {
    const uint32_t r0 = st->r[0], r1 = st->r[1], r2 = st->r[2], r3 = st->r[3], r4 = st->r[4];
    const uint32_t s1 = r1 * 5, s2 = r2 * 5, s3 = r3 * 5, s4 = r4 * 5;
    uint32_t h0 = st->h[0], h1 = st->h[1], h2 = st->h[2], h3 = st->h[3], h4 = st->h[4];

    while (len >= 16) {
        h0 += load32(m + 0) & 0x3ffffff;
        h1 += (load32(m + 3) >> 2) & 0x3ffffff;
        h2 += (load32(m + 6) >> 4) & 0x3ffffff;
        h3 += (load32(m + 9) >> 6) & 0x3ffffff;
        h4 += (load32(m + 12) >> 8) | hibit;

        uint64_t d0 = (uint64_t)h0 * r0 + (uint64_t)h1 * s4 + (uint64_t)h2 * s3 + (uint64_t)h3 * s2 +
                      (uint64_t)h4 * s1;
        uint64_t d1 = (uint64_t)h0 * r1 + (uint64_t)h1 * r0 + (uint64_t)h2 * s4 + (uint64_t)h3 * s3 +
                      (uint64_t)h4 * s2;
        uint64_t d2 = (uint64_t)h0 * r2 + (uint64_t)h1 * r1 + (uint64_t)h2 * r0 + (uint64_t)h3 * s4 +
                      (uint64_t)h4 * s3;
        uint64_t d3 = (uint64_t)h0 * r3 + (uint64_t)h1 * r2 + (uint64_t)h2 * r1 + (uint64_t)h3 * r0 +
                      (uint64_t)h4 * s4;
        uint64_t d4 = (uint64_t)h0 * r4 + (uint64_t)h1 * r3 + (uint64_t)h2 * r2 + (uint64_t)h3 * r1 +
                      (uint64_t)h4 * r0;

        uint64_t c = d0 >> 26;
        h0 = (uint32_t)d0 & 0x3ffffff;
        d1 += c;
        c = d1 >> 26;
        h1 = (uint32_t)d1 & 0x3ffffff;
        d2 += c;
        c = d2 >> 26;
        h2 = (uint32_t)d2 & 0x3ffffff;
        d3 += c;
        c = d3 >> 26;
        h3 = (uint32_t)d3 & 0x3ffffff;
        d4 += c;
        c = d4 >> 26;
        h4 = (uint32_t)d4 & 0x3ffffff;
        h0 += (uint32_t)c * 5;
        c = h0 >> 26;
        h0 &= 0x3ffffff;
        h1 += (uint32_t)c;

        m += 16;
        len -= 16;
    }

    st->h[0] = h0;
    st->h[1] = h1;
    st->h[2] = h2;
    st->h[3] = h3;
    st->h[4] = h4;
}

/* Streaming update over whole blocks. The leftover is buffered rather than padded here, because
 * padding is only correct at the very end of the message -- and the AEAD feeds the authenticator
 * several segments (AAD, padding, ciphertext, lengths) that must not each be treated as final. */
static void poly1305_update(poly1305_ctx *st, const uint8_t *m, size_t len) {
    if (st->buf_len) {
        size_t need = 16 - st->buf_len;
        size_t take = len < need ? len : need;
        memcpy(st->buf + st->buf_len, m, take);
        st->buf_len += take;
        m += take;
        len -= take;
        if (st->buf_len == 16) {
            poly1305_blocks(st, st->buf, 16, 1u << 24);
            st->buf_len = 0;
        }
    }
    size_t full = len & ~(size_t)15;
    if (full) {
        poly1305_blocks(st, m, full, 1u << 24);
        m += full;
        len -= full;
    }
    if (len) {
        memcpy(st->buf, m, len);
        st->buf_len = len;
    }
}

/* The final partial block carries the appended 1 bit; a message that ended on a block boundary sends
 * nothing extra. */
static void poly1305_finish_blocks(poly1305_ctx *st) {
    if (st->buf_len == 0) return;
    uint8_t tail[16];
    memset(tail, 0, sizeof tail);
    memcpy(tail, st->buf, st->buf_len);
    tail[st->buf_len] = 1;
    poly1305_blocks(st, tail, 16, 0);
    st->buf_len = 0;
}

static void poly1305_final(poly1305_ctx *st, uint8_t mac[16]) {
    uint32_t h0 = st->h[0], h1 = st->h[1], h2 = st->h[2], h3 = st->h[3], h4 = st->h[4];

    uint32_t c = h1 >> 26;
    h1 &= 0x3ffffff;
    h2 += c;
    c = h2 >> 26;
    h2 &= 0x3ffffff;
    h3 += c;
    c = h3 >> 26;
    h3 &= 0x3ffffff;
    h4 += c;
    c = h4 >> 26;
    h4 &= 0x3ffffff;
    h0 += c * 5;
    c = h0 >> 26;
    h0 &= 0x3ffffff;
    h1 += c;

    /* g = h + 5, and if that did not borrow then h was >= p and g is the reduced value */
    uint32_t g0 = h0 + 5;
    c = g0 >> 26;
    g0 &= 0x3ffffff;
    uint32_t g1 = h1 + c;
    c = g1 >> 26;
    g1 &= 0x3ffffff;
    uint32_t g2 = h2 + c;
    c = g2 >> 26;
    g2 &= 0x3ffffff;
    uint32_t g3 = h3 + c;
    c = g3 >> 26;
    g3 &= 0x3ffffff;
    uint32_t g4 = h4 + c - (1u << 26);

    uint32_t mask = (g4 >> 31) - 1;         /* all ones when g4 stayed non-negative */
    g0 &= mask;
    g1 &= mask;
    g2 &= mask;
    g3 &= mask;
    g4 &= mask;
    mask = ~mask;
    h0 = (h0 & mask) | g0;
    h1 = (h1 & mask) | g1;
    h2 = (h2 & mask) | g2;
    h3 = (h3 & mask) | g3;
    h4 = (h4 & mask) | g4;

    /* h is now < 2^130. Pack the 26-bit limbs into 32-bit words BEFORE adding the pad: the pad is a
     * 128-bit integer aligned to the word boundary, not to the limb boundary, and adding it limb-wise
     * gets the low bits right and everything above them wrong. */
    uint32_t w0 = (uint32_t)(h0 | (h1 << 26));
    uint32_t w1 = (uint32_t)((h1 >> 6) | (h2 << 20));
    uint32_t w2 = (uint32_t)((h2 >> 12) | (h3 << 14));
    uint32_t w3 = (uint32_t)((h3 >> 18) | (h4 << 8));

    uint64_t f = (uint64_t)w0 + st->pad[0];
    w0 = (uint32_t)f;
    f = (uint64_t)w1 + st->pad[1] + (f >> 32);
    w1 = (uint32_t)f;
    f = (uint64_t)w2 + st->pad[2] + (f >> 32);
    w2 = (uint32_t)f;
    f = (uint64_t)w3 + st->pad[3] + (f >> 32);
    w3 = (uint32_t)f;

    store32(mac + 0, w0);
    store32(mac + 4, w1);
    store32(mac + 8, w2);
    store32(mac + 12, w3);
}

void sler_poly1305(const uint8_t key[32], const uint8_t *msg, size_t len, uint8_t mac[16]) {
    poly1305_ctx st;
    poly1305_init(&st, key);
    poly1305_update(&st, msg, len);
    poly1305_finish_blocks(&st);
    poly1305_final(&st, mac);
}

/* ---------------------------------------------------------------- AEAD */

static void pad16(poly1305_ctx *st, size_t len) {
    static const uint8_t zeros[16] = {0};
    if (len % 16 != 0) poly1305_update(st, zeros, 16 - (len % 16));
}

static void mac_lengths(poly1305_ctx *st, size_t aad_len, size_t ct_len) {
    uint8_t lengths[8];
    uint64_t v = (uint64_t)aad_len;
    for (int i = 0; i < 8; i++) lengths[i] = (uint8_t)(v >> (8 * i));
    poly1305_update(st, lengths, 8);
    v = (uint64_t)ct_len;
    for (int i = 0; i < 8; i++) lengths[i] = (uint8_t)(v >> (8 * i));
    poly1305_update(st, lengths, 8);
}

int sler_chacha20_poly1305_seal(const uint8_t key[32], const uint8_t nonce[12],
                                const uint8_t *aad, size_t aad_len,
                                const uint8_t *plain, size_t plain_len,
                                uint8_t *out, uint8_t tag[16]) {
    if (!key || !nonce || !out || !tag) return -1;
    if ((aad_len && !aad) || (plain_len && !plain)) return -1;

    uint8_t otk[64];
    sler_chacha20_block(key, 0, nonce, otk);       /* the Poly1305 key is the first 32 bytes */

    sler_chacha20_xor(key, 1, nonce, plain, out, plain_len);

    poly1305_ctx st;
    poly1305_init(&st, otk);
    if (aad_len) poly1305_update(&st, aad, aad_len);
    pad16(&st, aad_len);
    if (plain_len) poly1305_update(&st, out, plain_len);
    pad16(&st, plain_len);
    mac_lengths(&st, aad_len, plain_len);
    poly1305_finish_blocks(&st);
    poly1305_final(&st, tag);
    return 0;
}

int sler_chacha20_poly1305_open(const uint8_t key[32], const uint8_t nonce[12],
                                const uint8_t *aad, size_t aad_len,
                                const uint8_t *ct, size_t ct_len,
                                uint8_t *out, const uint8_t tag[16]) {
    if (!key || !nonce || !out || !tag) return -1;
    if ((aad_len && !aad) || (ct_len && !ct)) return -1;

    uint8_t otk[64];
    sler_chacha20_block(key, 0, nonce, otk);

    poly1305_ctx st;
    poly1305_init(&st, otk);
    if (aad_len) poly1305_update(&st, aad, aad_len);
    pad16(&st, aad_len);
    if (ct_len) poly1305_update(&st, ct, ct_len);
    pad16(&st, ct_len);
    mac_lengths(&st, aad_len, ct_len);
    poly1305_finish_blocks(&st);

    uint8_t want[16];
    poly1305_final(&st, want);

    /* constant time: a tag comparison that exits early leaks where it disagreed */
    unsigned diff = 0;
    for (int i = 0; i < 16; i++) diff |= (unsigned)(want[i] ^ tag[i]);
    if (diff != 0) return -1;

    sler_chacha20_xor(key, 1, nonce, ct, out, ct_len);
    return 0;
}
