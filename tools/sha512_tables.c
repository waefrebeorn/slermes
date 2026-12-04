/* Re-derive the SHA-512 constants from their definitions and check the committed table.
 *
 *   K[i] = frac(cbrt(p_i)) * 2^64     over the first 80 primes
 *   H[i] = frac(sqrt(p_i)) * 2^64     over the first eight primes (SHA-384 uses primes 9..16)
 *
 * The fractional part is the detail that matters: the first K constant is 0x428a2f98d728ae22, which
 * is 0.2599... * 2^64, not 1.2599... * 2^64. Writing the check as an integer statement:
 *
 *   with r = floor(cbrt(p)),  k = floor((cbrt(p) - r) * 2^64)
 *     <=>  (r*2^64 + k)^3 <= p*2^192 < (r*2^64 + k + 1)^3
 *
 * and the same shape for the square roots. The powers reach 195 bits, so this runs on 256-bit limbs;
 * a floating-point check would "verify" exactly the numbers it produced.
 *
 * Usage: sha512_tables  -> exit 0 when the table matches, 1 otherwise.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../lib/libcrypto/sler_sha512_tables.h"

typedef unsigned __int128 u128;

typedef struct {
    uint64_t w[4];      /* little-endian limbs */
} u256;

static void u256_zero(u256 *a) { memset(a, 0, sizeof *a); }

static void u256_pow2(u256 *a, uint64_t p, int limbs) {
    u256_zero(a);
    a->w[limbs] = p;
}

static void u256_mul(u256 *out, const u256 *a, const u256 *b) {
    u256 r;
    u256_zero(&r);
    for (int i = 0; i < 4; i++) {
        if (a->w[i] == 0) continue;
        uint64_t carry = 0;
        for (int j = 0; i + j < 4; j++) {
            u128 cur = (u128)r.w[i + j] + (u128)a->w[i] * b->w[j] + carry;
            r.w[i + j] = (uint64_t)cur;
            carry = (uint64_t)(cur >> 64);
        }
    }
    *out = r;
}

/* base = r*2^64 + k, compared with p*2^(64*shift) for shift 3 (cube) or 2 (square). */
static int base_pow_leq(uint64_t r, uint64_t k, uint64_t p, int power, int shift) {
    u256 base, acc, bound;
    u256_zero(&base);
    base.w[0] = k;
    base.w[1] = r;

    acc = base;
    for (int i = 1; i < power; i++) u256_mul(&acc, &acc, &base);

    u256_pow2(&bound, p, shift);
    for (int i = 3; i >= 0; i--) {
        if (acc.w[i] != bound.w[i]) return acc.w[i] < bound.w[i];
    }
    return 1;
}

static uint64_t iroot_small(uint64_t p, int power) {
    uint64_t r = 0;
    for (;;) {
        uint64_t next = r + 1;
        /* next^power <= p, computed with care because next^3 can overflow 64 bits */
        u128 v = 1;
        int ok = 1;
        for (int i = 0; i < power; i++) {
            v *= next;
            if (v > (u128)p) { ok = 0; break; }
        }
        if (!ok) return r;
        r = next;
    }
}

static int verify(const char *name, int index, uint64_t value, uint64_t p, int power, int shift) {
    uint64_t r = iroot_small(p, power);
    if (base_pow_leq(r, value, p, power, shift) && !base_pow_leq(r, value + 1, p, power, shift)) return 1;
    printf("%s[%d]=%016llx is not frac(root%d(%llu))*2^64\n", name, index,
           (unsigned long long)value, power, (unsigned long long)p);
    return 0;
}

static int is_prime(uint64_t n) {
    if (n < 2) return 0;
    for (uint64_t d = 2; d * d <= n; d++) if (n % d == 0) return 0;
    return 1;
}

int main(void) {
    uint64_t primes[80];
    int found = 0;
    for (uint64_t c = 2; found < 80; c++) {
        if (is_prime(c)) primes[found++] = c;
    }

    int bad = 0;
    for (int i = 0; i < 80; i++) {
        if (!verify("K", i, SHA512_K[i], primes[i], 3, 3)) bad++;
    }
    for (int i = 0; i < 8; i++) {
        if (!verify("SHA512_H", i, SHA512_H[i], primes[i], 2, 2)) bad++;
        if (!verify("SHA384_H", i, SHA384_H[i], primes[8 + i], 2, 2)) bad++;
    }

    printf("%s (%d checked)\n",
           bad ? "TABLE DOES NOT MATCH ITS DEFINITION" : "table matches its definition", 96);
    return bad ? 1 : 0;
}
