/* SHA-512 and SHA-384.
 *
 * Added because 24 of the 80 RSA roots in the certifi bundle sign with SHA-384 or SHA-512, and a
 * verifier that cannot check the algorithm it meets is not a verifier -- it is a filter that passes
 * only the easy certificates.
 *
 * The round constants are not typed out: lib/libcrypto/sler_sha512_tables.h holds them, derived from
 * their definitions (cube roots and square roots of the first primes), and tools/sha512_tables.c
 * re-derives them with exact integer arithmetic to prove the table is what it claims to be.
 */

#include "sler_hash.h"

#include <string.h>

#include "sler_sha512_tables.h"

static uint64_t ror64(uint64_t x, int n) { return (x >> n) | (x << (64 - n)); }

static uint64_t load_be64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) v = (v << 8) | p[i];
    return v;
}

static void sha512_block(sler_sha512_ctx *st, const uint8_t *p) {
    uint64_t w[80];
    for (int i = 0; i < 16; i++) w[i] = load_be64(p + i * 8);
    for (int i = 16; i < 80; i++) {
        uint64_t s0 = ror64(w[i - 15], 1) ^ ror64(w[i - 15], 8) ^ (w[i - 15] >> 7);
        uint64_t s1 = ror64(w[i - 2], 19) ^ ror64(w[i - 2], 61) ^ (w[i - 2] >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint64_t a = st->h[0], b = st->h[1], c = st->h[2], d = st->h[3];
    uint64_t e = st->h[4], f = st->h[5], g = st->h[6], hh = st->h[7];

    for (int i = 0; i < 80; i++) {
        uint64_t S1 = ror64(e, 14) ^ ror64(e, 18) ^ ror64(e, 41);
        uint64_t ch = (e & f) ^ (~e & g);
        uint64_t t1 = hh + S1 + ch + SHA512_K[i] + w[i];
        uint64_t S0 = ror64(a, 28) ^ ror64(a, 34) ^ ror64(a, 39);
        uint64_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint64_t t2 = S0 + maj;
        hh = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    st->h[0] += a; st->h[1] += b; st->h[2] += c; st->h[3] += d;
    st->h[4] += e; st->h[5] += f; st->h[6] += g; st->h[7] += hh;
}

void sler_sha512_init(sler_sha512_ctx *st) {
    memcpy(st->h, SHA512_H, sizeof SHA512_H);
    st->len = 0;
}

void sler_sha384_init(sler_sha512_ctx *st) {
    memcpy(st->h, SHA384_H, sizeof SHA384_H);
    st->len = 0;
}

void sler_sha512_update(sler_sha512_ctx *st, const void *data, size_t len) {
    const uint8_t *p = data;
    size_t have = (size_t)(st->len % 128);
    st->len += len;
    while (len > 0) {
        size_t take = 128 - have;
        if (take > len) take = len;
        memcpy(st->buf + have, p, take);
        have += take;
        p += take;
        len -= take;
        if (have == 128) {
            sha512_block(st, st->buf);
            have = 0;
        }
    }
}

/* The padding is the SHA-256 construction with a 128-byte block and a 16-byte big-endian length.
 * Lengths beyond 2^64 bits are not reachable here, so the high half is written as zero. */
static void sha512_finish(sler_sha512_ctx *st, uint8_t *out, int out_bytes) {
    uint64_t bits = st->len * 8;
    uint8_t pad = 0x80;
    sler_sha512_update(st, &pad, 1);
    uint8_t zero = 0;
    while (st->len % 128 != 112) sler_sha512_update(st, &zero, 1);
    uint8_t lenbe[16];
    memset(lenbe, 0, sizeof lenbe);
    for (int i = 0; i < 8; i++) lenbe[15 - i] = (uint8_t)(bits >> (8 * i));
    sler_sha512_update(st, lenbe, 16);

    for (int i = 0; i < out_bytes; i++) {
        int word = i / 8;
        int shift = 56 - (i % 8) * 8;
        out[i] = (uint8_t)(st->h[word] >> shift);
    }
}

void sler_sha512_final(sler_sha512_ctx *st, uint8_t out[64]) { sha512_finish(st, out, 64); }
void sler_sha384_final(sler_sha512_ctx *st, uint8_t out[48]) { sha512_finish(st, out, 48); }

void sler_sha512(const void *data, size_t len, uint8_t out[64]) {
    sler_sha512_ctx st;
    sler_sha512_init(&st);
    sler_sha512_update(&st, data, len);
    sler_sha512_final(&st, out);
}

void sler_sha384(const void *data, size_t len, uint8_t out[48]) {
    sler_sha512_ctx st;
    sler_sha384_init(&st);
    sler_sha512_update(&st, data, len);
    sler_sha384_final(&st, out);
}
