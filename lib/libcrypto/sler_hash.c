/* SHA-256, SHA-1 and MD5, implemented in C11.
 *
 * These exist because the tree's digests all came from OpenSSL, and the first step toward a
 * self-contained crypto layer is having the primitives rather than the calls. Each is the textbook
 * construction, written to be read: the message schedule is explicit, the round constants are the
 * published ones, and the padding is spelled out.
 *
 * Correctness is established by tools/crypto_vectors.c against the published vectors (FIPS 180-4 and
 * RFC 1321), not by inspection.
 */

#include "sler_hash.h"

#include <string.h>

/* ---------------------------------------------------------------- SHA-256 */

static const uint32_t K256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t ror32(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

static void sha256_block(sler_sha256_ctx *st, const uint8_t *p) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)p[i * 4] << 24) | ((uint32_t)p[i * 4 + 1] << 16) |
               ((uint32_t)p[i * 4 + 2] << 8) | (uint32_t)p[i * 4 + 3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ror32(w[i - 15], 7) ^ ror32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ror32(w[i - 2], 17) ^ ror32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = st->h[0], b = st->h[1], c = st->h[2], d = st->h[3];
    uint32_t e = st->h[4], f = st->h[5], g = st->h[6], hh = st->h[7];

    for (int i = 0; i < 64; i++) {
        uint32_t S1 = ror32(e, 6) ^ ror32(e, 11) ^ ror32(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = hh + S1 + ch + K256[i] + w[i];
        uint32_t S0 = ror32(a, 2) ^ ror32(a, 13) ^ ror32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = S0 + maj;
        hh = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }

    st->h[0] += a; st->h[1] += b; st->h[2] += c; st->h[3] += d;
    st->h[4] += e; st->h[5] += f; st->h[6] += g; st->h[7] += hh;
}

void sler_sha256_init(sler_sha256_ctx *st) {
    st->h[0] = 0x6a09e667; st->h[1] = 0xbb67ae85; st->h[2] = 0x3c6ef372; st->h[3] = 0xa54ff53a;
    st->h[4] = 0x510e527f; st->h[5] = 0x9b05688c; st->h[6] = 0x1f83d9ab; st->h[7] = 0x5be0cd19;
    st->len = 0;
}

void sler_sha256_update(sler_sha256_ctx *st, const void *data, size_t len) {
    const uint8_t *p = data;
    size_t have = (size_t)(st->len % 64);      /* buffered bytes, derived from the total */
    st->len += len;
    while (len > 0) {
        size_t take = 64 - have;
        if (take > len) take = len;
        memcpy(st->buf + have, p, take);
        have += take;
        p += take;
        len -= take;
        if (have == 64) {
            sha256_block(st, st->buf);
            have = 0;
        }
    }
}

void sler_sha256_final(sler_sha256_ctx *st, uint8_t out[32]) {
    uint64_t bits = st->len * 8;
    uint8_t pad = 0x80;
    sler_sha256_update(st, &pad, 1);
    uint8_t zero = 0;
    while (st->len % 64 != 56) sler_sha256_update(st, &zero, 1);
    uint8_t lenbe[8];
    for (int i = 0; i < 8; i++) lenbe[i] = (uint8_t)(bits >> (56 - 8 * i));
    sler_sha256_update(st, lenbe, 8);
    for (int i = 0; i < 8; i++) {
        out[i * 4] = (uint8_t)(st->h[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(st->h[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(st->h[i] >> 8);
        out[i * 4 + 3] = (uint8_t)st->h[i];
    }
}

void sler_sha256(const void *data, size_t len, uint8_t out[32]) {
    sler_sha256_ctx st;
    sler_sha256_init(&st);
    sler_sha256_update(&st, data, len);
    sler_sha256_final(&st, out);
}

/* ---------------------------------------------------------------- SHA-1 */

static uint32_t rol32(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }

static void sha1_block(sler_sha1_ctx *st, const uint8_t *p) {
    uint32_t w[80];
    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)p[i * 4] << 24) | ((uint32_t)p[i * 4 + 1] << 16) |
               ((uint32_t)p[i * 4 + 2] << 8) | (uint32_t)p[i * 4 + 3];
    }
    for (int i = 16; i < 80; i++) w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

    uint32_t a = st->h[0], b = st->h[1], c = st->h[2], d = st->h[3], e = st->h[4];
    for (int i = 0; i < 80; i++) {
        uint32_t f, k;
        if (i < 20) { f = (b & c) | (~b & d); k = 0x5a827999; }
        else if (i < 40) { f = b ^ c ^ d; k = 0x6ed9eba1; }
        else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8f1bbcdc; }
        else { f = b ^ c ^ d; k = 0xca62c1d6; }
        uint32_t t = rol32(a, 5) + f + e + k + w[i];
        e = d; d = c; c = rol32(b, 30); b = a; a = t;
    }
    st->h[0] += a; st->h[1] += b; st->h[2] += c; st->h[3] += d; st->h[4] += e;
}

void sler_sha1_init(sler_sha1_ctx *st) {
    st->h[0] = 0x67452301; st->h[1] = 0xefcdab89; st->h[2] = 0x98badcfe;
    st->h[3] = 0x10325476; st->h[4] = 0xc3d2e1f0;
    st->len = 0;
}

void sler_sha1_update(sler_sha1_ctx *st, const void *data, size_t len) {
    const uint8_t *p = data;
    size_t have = (size_t)(st->len % 64);      /* buffered bytes, derived from the total */
    st->len += len;
    while (len > 0) {
        size_t take = 64 - have;
        if (take > len) take = len;
        memcpy(st->buf + have, p, take);
        have += take;
        p += take;
        len -= take;
        if (have == 64) {
            sha1_block(st, st->buf);
            have = 0;
        }
    }
}

void sler_sha1_final(sler_sha1_ctx *st, uint8_t out[20]) {
    uint64_t bits = st->len * 8;
    uint8_t pad = 0x80;
    sler_sha1_update(st, &pad, 1);
    uint8_t zero = 0;
    while (st->len % 64 != 56) sler_sha1_update(st, &zero, 1);
    uint8_t lenbe[8];
    for (int i = 0; i < 8; i++) lenbe[i] = (uint8_t)(bits >> (56 - 8 * i));
    sler_sha1_update(st, lenbe, 8);
    for (int i = 0; i < 5; i++) {
        out[i * 4] = (uint8_t)(st->h[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(st->h[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(st->h[i] >> 8);
        out[i * 4 + 3] = (uint8_t)st->h[i];
    }
}

void sler_sha1(const void *data, size_t len, uint8_t out[20]) {
    sler_sha1_ctx st;
    sler_sha1_init(&st);
    sler_sha1_update(&st, data, len);
    sler_sha1_final(&st, out);
}

/* ---------------------------------------------------------------- MD5 */

static const uint32_t MD5_K[64] = {
    0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
    0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
    0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
    0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
    0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
    0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
    0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
    0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
};

static const int MD5_S[64] = {
    7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
    5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
    4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
    6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21
};

static void md5_block(sler_md5_ctx *st, const uint8_t *p) {
    uint32_t m[16];
    for (int i = 0; i < 16; i++) {
        m[i] = (uint32_t)p[i * 4] | ((uint32_t)p[i * 4 + 1] << 8) |
               ((uint32_t)p[i * 4 + 2] << 16) | ((uint32_t)p[i * 4 + 3] << 24);
    }
    uint32_t a = st->h[0], b = st->h[1], c = st->h[2], d = st->h[3];
    for (int i = 0; i < 64; i++) {
        uint32_t f;
        int g;
        if (i < 16) { f = (b & c) | (~b & d); g = i; }
        else if (i < 32) { f = (d & b) | (~d & c); g = (5 * i + 1) % 16; }
        else if (i < 48) { f = b ^ c ^ d; g = (3 * i + 5) % 16; }
        else { f = c ^ (b | ~d); g = (7 * i) % 16; }
        uint32_t tmp = d;
        d = c;
        c = b;
        b = b + rol32(a + f + MD5_K[i] + m[g], MD5_S[i]);
        a = tmp;
    }
    st->h[0] += a; st->h[1] += b; st->h[2] += c; st->h[3] += d;
}

void sler_md5_init(sler_md5_ctx *st) {
    st->h[0] = 0x67452301; st->h[1] = 0xefcdab89; st->h[2] = 0x98badcfe; st->h[3] = 0x10325476;
    st->len = 0;
}

void sler_md5_update(sler_md5_ctx *st, const void *data, size_t len) {
    const uint8_t *p = data;
    size_t have = (size_t)(st->len % 64);      /* buffered bytes, derived from the total */
    st->len += len;
    while (len > 0) {
        size_t take = 64 - have;
        if (take > len) take = len;
        memcpy(st->buf + have, p, take);
        have += take;
        p += take;
        len -= take;
        if (have == 64) {
            md5_block(st, st->buf);
            have = 0;
        }
    }
}

void sler_md5_final(sler_md5_ctx *st, uint8_t out[16]) {
    uint64_t bits = st->len * 8;
    uint8_t pad = 0x80;
    sler_md5_update(st, &pad, 1);
    uint8_t zero = 0;
    while (st->len % 64 != 56) sler_md5_update(st, &zero, 1);
    uint8_t lenle[8];
    for (int i = 0; i < 8; i++) lenle[i] = (uint8_t)(bits >> (8 * i));
    sler_md5_update(st, lenle, 8);
    for (int i = 0; i < 4; i++) {
        out[i * 4] = (uint8_t)st->h[i];
        out[i * 4 + 1] = (uint8_t)(st->h[i] >> 8);
        out[i * 4 + 2] = (uint8_t)(st->h[i] >> 16);
        out[i * 4 + 3] = (uint8_t)(st->h[i] >> 24);
    }
}

void sler_md5(const void *data, size_t len, uint8_t out[16]) {
    sler_md5_ctx st;
    sler_md5_init(&st);
    sler_md5_update(&st, data, len);
    sler_md5_final(&st, out);
}

/* ---------------------------------------------------------------- HMAC */

void sler_hmac_sha256(const void *key, size_t key_len, const void *data, size_t data_len, uint8_t out[32]) {
    uint8_t k[64];
    memset(k, 0, sizeof k);
    if (key_len > 64) sler_sha256(key, key_len, k);
    else memcpy(k, key, key_len);

    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; i++) { ipad[i] = (uint8_t)(k[i] ^ 0x36); opad[i] = (uint8_t)(k[i] ^ 0x5c); }

    sler_sha256_ctx st;
    sler_sha256_init(&st);
    sler_sha256_update(&st, ipad, 64);
    sler_sha256_update(&st, data, data_len);
    uint8_t inner[32];
    sler_sha256_final(&st, inner);

    sler_sha256_init(&st);
    sler_sha256_update(&st, opad, 64);
    sler_sha256_update(&st, inner, 32);
    sler_sha256_final(&st, out);
}

void sler_hmac_sha1(const void *key, size_t key_len, const void *data, size_t data_len, uint8_t out[20]) {
    uint8_t k[64];
    memset(k, 0, sizeof k);
    if (key_len > 64) sler_sha1(key, key_len, k);
    else memcpy(k, key, key_len);

    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; i++) { ipad[i] = (uint8_t)(k[i] ^ 0x36); opad[i] = (uint8_t)(k[i] ^ 0x5c); }

    sler_sha1_ctx st;
    sler_sha1_init(&st);
    sler_sha1_update(&st, ipad, 64);
    sler_sha1_update(&st, data, data_len);
    uint8_t inner[20];
    sler_sha1_final(&st, inner);

    sler_sha1_init(&st);
    sler_sha1_update(&st, opad, 64);
    sler_sha1_update(&st, inner, 20);
    sler_sha1_final(&st, out);
}

void sler_hmac_md5(const void *key, size_t key_len, const void *data, size_t data_len, uint8_t out[16]) {
    uint8_t k[64];
    memset(k, 0, sizeof k);
    if (key_len > 64) sler_md5(key, key_len, k);
    else memcpy(k, key, key_len);

    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; i++) { ipad[i] = (uint8_t)(k[i] ^ 0x36); opad[i] = (uint8_t)(k[i] ^ 0x5c); }

    sler_md5_ctx st;
    sler_md5_init(&st);
    sler_md5_update(&st, ipad, 64);
    sler_md5_update(&st, data, data_len);
    uint8_t inner[16];
    sler_md5_final(&st, inner);

    sler_md5_init(&st);
    sler_md5_update(&st, opad, 64);
    sler_md5_update(&st, inner, 16);
    sler_md5_final(&st, out);
}
