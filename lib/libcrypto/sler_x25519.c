/* X25519 (RFC 7748): the Diffie-Hellman function TLS 1.3 clients negotiate first.
 *
 * Field arithmetic mod 2^255 - 19 with five 51-bit limbs and 128-bit products, so no carry can be
 * lost and the reduction of 2^255 is a multiply by 19 rather than a division. The scalar
 * multiplication is the Montgomery ladder: it touches the same operations for every bit, which is why
 * it is used for secrets where a double-and-add would leak the scalar through timing.
 *
 * Caveat stated plainly: the ladder here is constant-time in the sequence of operations but not
 * audited for microarchitectural timing, and it does not use vectorised limb arithmetic. It is
 * correct before it is fast, and RFC 7748's vectors are what say so.
 */

#include "sler_x25519.h"

#include <string.h>

typedef struct {
    uint64_t v[5];      /* limbs of 51 bits, little-endian */
} fe25519;

#define MASK51 0x7ffffffffffffULL
#define A24 121665ULL

static uint64_t load64(const uint8_t *p) {
    uint64_t v = 0;
    for (int i = 7; i >= 0; i--) v = (v << 8) | p[i];
    return v;
}

static void store64(uint8_t *p, uint64_t v) {
    for (int i = 0; i < 8; i++) p[i] = (uint8_t)(v >> (8 * i));
}

static void fe_0(fe25519 *r) { memset(r, 0, sizeof *r); }

static void fe_1(fe25519 *r) {
    memset(r, 0, sizeof *r);
    r->v[0] = 1;
}

static void fe_copy(fe25519 *r, const fe25519 *a) { *r = *a; }

static void fe_add(fe25519 *r, const fe25519 *a, const fe25519 *b) {
    for (int i = 0; i < 5; i++) r->v[i] = a->v[i] + b->v[i];
}

/* r = a - b, adding 2p first so every limb stays non-negative. p in limb form is
 * (2^51-19, 2^51-1, 2^51-1, 2^51-1, 2^51-1). */
static void fe_sub(fe25519 *r, const fe25519 *a, const fe25519 *b) {
    /* 2p in limb form: (2*(2^51-19), 2*(2^51-1), ...). Written as arithmetic rather than hex
     * literals because the first version of this function had a literal one hex digit short, which
     * turned every subtraction into a value that only missed its reduction at the very end. */
    const uint64_t two_p0 = 2 * (0x7ffffffffffffULL - 18);
    const uint64_t two_p = 2 * 0x7ffffffffffffULL;
    r->v[0] = a->v[0] + two_p0 - b->v[0];
    for (int i = 1; i < 5; i++) r->v[i] = a->v[i] + two_p - b->v[i];
}

static void fe_carry(fe25519 *r) {
    uint64_t c;
    c = r->v[0] >> 51; r->v[0] &= MASK51; r->v[1] += c;
    c = r->v[1] >> 51; r->v[1] &= MASK51; r->v[2] += c;
    c = r->v[2] >> 51; r->v[2] &= MASK51; r->v[3] += c;
    c = r->v[3] >> 51; r->v[3] &= MASK51; r->v[4] += c;
    c = r->v[4] >> 51; r->v[4] &= MASK51; r->v[0] += c * 19;
    c = r->v[0] >> 51; r->v[0] &= MASK51; r->v[1] += c;
}

static void fe_mul(fe25519 *r, const fe25519 *a, const fe25519 *b) {
    unsigned __int128 t0, t1, t2, t3, t4;
    const uint64_t a0 = a->v[0], a1 = a->v[1], a2 = a->v[2], a3 = a->v[3], a4 = a->v[4];
    const uint64_t b0 = b->v[0], b1 = b->v[1], b2 = b->v[2], b3 = b->v[3], b4 = b->v[4];

    /* 2^255 = 19 mod p, so a term that would land in limb 5 wraps into limb 0 scaled by 19 */
    t0 = (unsigned __int128)a0 * b0 + (unsigned __int128)19 * ((unsigned __int128)a1 * b4 +
         (unsigned __int128)a2 * b3 + (unsigned __int128)a3 * b2 + (unsigned __int128)a4 * b1);
    t1 = (unsigned __int128)a0 * b1 + (unsigned __int128)a1 * b0 +
         (unsigned __int128)19 * ((unsigned __int128)a2 * b4 + (unsigned __int128)a3 * b3 +
                                  (unsigned __int128)a4 * b2);
    t2 = (unsigned __int128)a0 * b2 + (unsigned __int128)a1 * b1 + (unsigned __int128)a2 * b0 +
         (unsigned __int128)19 * ((unsigned __int128)a3 * b4 + (unsigned __int128)a4 * b3);
    t3 = (unsigned __int128)a0 * b3 + (unsigned __int128)a1 * b2 + (unsigned __int128)a2 * b1 +
         (unsigned __int128)a3 * b0 + (unsigned __int128)19 * ((unsigned __int128)a4 * b4);
    t4 = (unsigned __int128)a0 * b4 + (unsigned __int128)a1 * b3 + (unsigned __int128)a2 * b2 +
         (unsigned __int128)a3 * b1 + (unsigned __int128)a4 * b0;

    uint64_t c;
    c = (uint64_t)(t0 >> 51); r->v[0] = (uint64_t)t0 & MASK51; t1 += c;
    c = (uint64_t)(t1 >> 51); r->v[1] = (uint64_t)t1 & MASK51; t2 += c;
    c = (uint64_t)(t2 >> 51); r->v[2] = (uint64_t)t2 & MASK51; t3 += c;
    c = (uint64_t)(t3 >> 51); r->v[3] = (uint64_t)t3 & MASK51; t4 += c;
    c = (uint64_t)(t4 >> 51); r->v[4] = (uint64_t)t4 & MASK51;
    r->v[0] += c * 19;
    c = r->v[0] >> 51; r->v[0] &= MASK51; r->v[1] += c;
}

static void fe_sq(fe25519 *r, const fe25519 *a) { fe_mul(r, a, a); }

static void fe_cswap(fe25519 *a, fe25519 *b, uint64_t swap) {
    uint64_t mask = (uint64_t)0 - swap;
    for (int i = 0; i < 5; i++) {
        uint64_t x = (a->v[i] ^ b->v[i]) & mask;
        a->v[i] ^= x;
        b->v[i] ^= x;
    }
}

static void fe_frombytes(fe25519 *r, const uint8_t s[32]) {
    r->v[0] = load64(s + 0) & MASK51;
    r->v[1] = (load64(s + 6) >> 3) & MASK51;
    r->v[2] = (load64(s + 12) >> 6) & MASK51;
    r->v[3] = (load64(s + 19) >> 1) & MASK51;
    r->v[4] = (load64(s + 24) >> 12) & MASK51;
    r->v[4] &= MASK51;              /* the top bit is ignored, as RFC 7748 requires */
}

static void fe_tobytes(uint8_t s[32], const fe25519 *a) {
    fe25519 t = *a;
    fe_carry(&t);

    /* t < 2^255 now; one more conditional pass subtracts p if t >= p */
    uint64_t q = (t.v[0] + 19) >> 51;
    q = (t.v[1] + q) >> 51;
    q = (t.v[2] + q) >> 51;
    q = (t.v[3] + q) >> 51;
    q = (t.v[4] + q) >> 51;
    t.v[0] += 19 * q;

    uint64_t c;
    c = t.v[0] >> 51; t.v[0] &= MASK51; t.v[1] += c;
    c = t.v[1] >> 51; t.v[1] &= MASK51; t.v[2] += c;
    c = t.v[2] >> 51; t.v[2] &= MASK51; t.v[3] += c;
    c = t.v[3] >> 51; t.v[3] &= MASK51; t.v[4] += c;
    t.v[4] &= MASK51;

    uint64_t w0 = t.v[0] | (t.v[1] << 51);
    uint64_t w1 = (t.v[1] >> 13) | (t.v[2] << 38);
    uint64_t w2 = (t.v[2] >> 26) | (t.v[3] << 25);
    uint64_t w3 = (t.v[3] >> 39) | (t.v[4] << 12);
    store64(s + 0, w0);
    store64(s + 8, w1);
    store64(s + 16, w2);
    store64(s + 24, w3);
}

/* r = z^(p-2) = z^(2^255-21), by square and multiply over the fixed exponent */
static void fe_invert(fe25519 *r, const fe25519 *z) {
    fe25519 base = *z;
    fe25519 acc;
    fe_1(&acc);
    for (int i = 254; i >= 0; i--) {
        fe_sq(&acc, &acc);
        /* p - 2 = 2^255 - 21 = 0x7fff...ffeb: every bit from 0 to 254 is set except bits 2 and 4
         * (20 = 0b10100), so those two are the squares with no multiply. */
        if (i != 2 && i != 4) fe_mul(&acc, &acc, &base);
    }
    *r = acc;
}

void sler_x25519(uint8_t out[32], const uint8_t scalar[32], const uint8_t point[32]) {
    uint8_t k[32];
    memcpy(k, scalar, 32);
    k[0] &= 248;
    k[31] &= 127;
    k[31] |= 64;

    fe25519 x1, x2, z2, x3, z3;
    fe_frombytes(&x1, point);
    fe_1(&x2);
    fe_0(&z2);
    fe_copy(&x3, &x1);
    fe_1(&z3);

    uint64_t swap = 0;
    for (int i = 254; i >= 0; i--) {
        uint64_t bit = (k[i >> 3] >> (i & 7)) & 1;
        swap ^= bit;
        fe_cswap(&x2, &x3, swap);
        fe_cswap(&z2, &z3, swap);
        swap = bit;

        fe25519 a, aa, b, bb, e, c, d, da, cb, t;
        fe_add(&a, &x2, &z2);
        fe_sq(&aa, &a);
        fe_sub(&b, &x2, &z2);
        fe_sq(&bb, &b);
        fe_sub(&e, &aa, &bb);
        fe_add(&c, &x3, &z3);
        fe_sub(&d, &x3, &z3);
        fe_mul(&da, &d, &a);
        fe_mul(&cb, &c, &b);

        fe_add(&t, &da, &cb);
        fe_sq(&x3, &t);
        fe_sub(&t, &da, &cb);
        fe_sq(&t, &t);
        fe_mul(&z3, &x1, &t);

        fe_mul(&x2, &aa, &bb);
        fe25519 a24e;
        fe_mul(&a24e, &e, &(fe25519){{A24, 0, 0, 0, 0}});
        fe_add(&t, &aa, &a24e);
        fe_mul(&z2, &e, &t);
    }

    fe_cswap(&x2, &x3, swap);
    fe_cswap(&z2, &z3, swap);

    fe25519 zinv;
    fe_invert(&zinv, &z2);
    fe_mul(&x2, &x2, &zinv);
    fe_tobytes(out, &x2);
}

int sler_x25519_is_zero(const uint8_t v[32]) {
    unsigned acc = 0;
    for (int i = 0; i < 32; i++) acc |= v[i];
    return acc == 0;
}
