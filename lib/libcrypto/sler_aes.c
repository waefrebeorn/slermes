/* AES-128/192/256 with ECB, CBC and GCM, in C11.
 *
 * The S-box is generated, not typed: `tools/aes_tables.c` derives it from the GF(2^8) inverse and
 * the affine transform into `sler_aes_tables.h`. Hand-copied S-boxes are the classic place for a
 * single wrong entry that only shows up on some inputs.
 *
 * Correctness is pinned by FIPS-197 (block cipher), SP 800-38A (CBC) and the GCM specification's
 * test cases, run by tools/crypto_vectors.c.
 */

#include "sler_aes.h"

#include <string.h>

#include "sler_aes_tables.h"

void sler_aes_init(sler_aes *a, const uint8_t *key, size_t key_len) {
    a->rounds = key_len == 16 ? 10 : key_len == 24 ? 12 : 14;
    a->key_len = key_len;
    memcpy(a->rk, key, key_len);

    /* Key expansion: every word after the first key_len/4 comes from the previous one, with
     * RotWord/SubWord and the round constant at multiples of the key length. */
    int nk = (int)(key_len / 4);
    int total = 4 * (a->rounds + 1);
    uint8_t rcon = 1;
    for (int i = nk; i < total; i++) {
        uint8_t t[4];
        memcpy(t, a->rk + (i - 1) * 4, 4);
        if (i % nk == 0) {
            uint8_t first = t[0];
            t[0] = (uint8_t)(SBOX[t[1]] ^ rcon);
            t[1] = SBOX[t[2]];
            t[2] = SBOX[t[3]];
            t[3] = SBOX[first];
            rcon = (uint8_t)((rcon << 1) ^ (rcon & 0x80 ? 0x1b : 0));
        } else if (nk > 6 && i % nk == 4) {
            for (int j = 0; j < 4; j++) t[j] = SBOX[t[j]];
        }
        for (int j = 0; j < 4; j++) a->rk[i * 4 + j] = (uint8_t)(a->rk[(i - nk) * 4 + j] ^ t[j]);
    }
}

static void add_round_key(uint8_t s[16], const uint8_t *rk) {
    for (int i = 0; i < 16; i++) s[i] ^= rk[i];
}

static void sub_bytes(uint8_t s[16]) {
    for (int i = 0; i < 16; i++) s[i] = SBOX[s[i]];
}

static void inv_sub_bytes(uint8_t s[16]) {
    for (int i = 0; i < 16; i++) s[i] = INV_SBOX[s[i]];
}

/* The state is column-major: byte i of the block is row i%4, column i/4. */
static void shift_rows(uint8_t s[16]) {
    uint8_t t;
    /* row 1 left by 1 */
    t = s[1]; s[1] = s[5]; s[5] = s[9]; s[9] = s[13]; s[13] = t;
    /* row 2 left by 2 */
    t = s[2]; s[2] = s[10]; s[10] = t;
    t = s[6]; s[6] = s[14]; s[14] = t;
    /* row 3 left by 3 (same as right by 1) */
    t = s[15]; s[15] = s[11]; s[11] = s[7]; s[7] = s[3]; s[3] = t;
}

static void inv_shift_rows(uint8_t s[16]) {
    uint8_t t;
    t = s[13]; s[13] = s[9]; s[9] = s[5]; s[5] = s[1]; s[1] = t;
    t = s[2]; s[2] = s[10]; s[10] = t;
    t = s[6]; s[6] = s[14]; s[14] = t;
    t = s[3]; s[3] = s[7]; s[7] = s[11]; s[11] = s[15]; s[15] = t;
}

static uint8_t xtime(uint8_t x) { return (uint8_t)((x << 1) ^ ((x & 0x80) ? 0x1b : 0)); }

static uint8_t gmul(uint8_t a, uint8_t b) {
    uint8_t r = 0;
    for (int i = 0; i < 8; i++) {
        if (b & 1) r ^= a;
        b >>= 1;
        a = xtime(a);
    }
    return r;
}

static void mix_columns(uint8_t s[16]) {
    for (int c = 0; c < 4; c++) {
        uint8_t *p = s + c * 4;
        uint8_t a0 = p[0], a1 = p[1], a2 = p[2], a3 = p[3];
        p[0] = (uint8_t)(gmul(a0, 2) ^ gmul(a1, 3) ^ a2 ^ a3);
        p[1] = (uint8_t)(a0 ^ gmul(a1, 2) ^ gmul(a2, 3) ^ a3);
        p[2] = (uint8_t)(a0 ^ a1 ^ gmul(a2, 2) ^ gmul(a3, 3));
        p[3] = (uint8_t)(gmul(a0, 3) ^ a1 ^ a2 ^ gmul(a3, 2));
    }
}

static void inv_mix_columns(uint8_t s[16]) {
    for (int c = 0; c < 4; c++) {
        uint8_t *p = s + c * 4;
        uint8_t a0 = p[0], a1 = p[1], a2 = p[2], a3 = p[3];
        p[0] = (uint8_t)(gmul(a0, 14) ^ gmul(a1, 11) ^ gmul(a2, 13) ^ gmul(a3, 9));
        p[1] = (uint8_t)(gmul(a0, 9) ^ gmul(a1, 14) ^ gmul(a2, 11) ^ gmul(a3, 13));
        p[2] = (uint8_t)(gmul(a0, 13) ^ gmul(a1, 9) ^ gmul(a2, 14) ^ gmul(a3, 11));
        p[3] = (uint8_t)(gmul(a0, 11) ^ gmul(a1, 13) ^ gmul(a2, 9) ^ gmul(a3, 14));
    }
}

void sler_aes_encrypt_block(const sler_aes *a, const uint8_t in[16], uint8_t out[16]) {
    uint8_t s[16];
    memcpy(s, in, 16);
    add_round_key(s, a->rk);
    for (int round = 1; round < a->rounds; round++) {
        sub_bytes(s);
        shift_rows(s);
        mix_columns(s);
        add_round_key(s, a->rk + round * 16);
    }
    sub_bytes(s);
    shift_rows(s);
    add_round_key(s, a->rk + a->rounds * 16);
    memcpy(out, s, 16);
}

void sler_aes_decrypt_block(const sler_aes *a, const uint8_t in[16], uint8_t out[16]) {
    uint8_t s[16];
    memcpy(s, in, 16);
    add_round_key(s, a->rk + a->rounds * 16);
    for (int round = a->rounds - 1; round >= 0; round--) {
        inv_shift_rows(s);
        inv_sub_bytes(s);
        add_round_key(s, a->rk + round * 16);
        if (round > 0) inv_mix_columns(s);
    }
    memcpy(out, s, 16);
}

/* ---------------------------------------------------------------- ECB / CBC */

void sler_aes_ecb_encrypt(const sler_aes *a, const uint8_t *in, size_t len, uint8_t *out) {
    for (size_t i = 0; i + 16 <= len; i += 16) sler_aes_encrypt_block(a, in + i, out + i);
}

void sler_aes_ecb_decrypt(const sler_aes *a, const uint8_t *in, size_t len, uint8_t *out) {
    for (size_t i = 0; i + 16 <= len; i += 16) sler_aes_decrypt_block(a, in + i, out + i);
}

void sler_aes_cbc_encrypt(const sler_aes *a, uint8_t iv[16], const uint8_t *in, size_t len, uint8_t *out) {
    uint8_t block[16];
    for (size_t i = 0; i + 16 <= len; i += 16) {
        for (int j = 0; j < 16; j++) block[j] = (uint8_t)(in[i + j] ^ iv[j]);
        sler_aes_encrypt_block(a, block, out + i);
        memcpy(iv, out + i, 16);
    }
}

void sler_aes_cbc_decrypt(const sler_aes *a, uint8_t iv[16], const uint8_t *in, size_t len, uint8_t *out) {
    uint8_t cipher[16], plain[16];
    for (size_t i = 0; i + 16 <= len; i += 16) {
        memcpy(cipher, in + i, 16);
        sler_aes_decrypt_block(a, in + i, plain);
        for (int j = 0; j < 16; j++) out[i + j] = (uint8_t)(plain[j] ^ iv[j]);
        memcpy(iv, cipher, 16);
    }
}

/* ---------------------------------------------------------------- GCM */

/* GF(2^128) multiplication as the GCM specification defines it: right shift, reduce by R when the
 * low bit was set. Bit order is reversed relative to a naive big-endian interpretation, which is why
 * this does not look like the usual carry-less multiply. */
static void gf128_mul(uint8_t x[16], const uint8_t h[16]) {
    uint8_t z[16] = {0}, v[16];
    memcpy(v, h, 16);
    for (int i = 0; i < 128; i++) {
        if (x[i / 8] & (0x80 >> (i % 8))) {
            for (int j = 0; j < 16; j++) z[j] ^= v[j];
        }
        int lsb = v[15] & 1;
        for (int j = 15; j > 0; j--) v[j] = (uint8_t)((v[j] >> 1) | (v[j - 1] << 7));
        v[0] >>= 1;
        if (lsb) v[0] ^= 0xe1;
    }
    memcpy(x, z, 16);
}

static void ghash(const uint8_t h[16], const uint8_t *aad, size_t aad_len,
                  const uint8_t *ct, size_t ct_len, uint8_t out[16]) {
    uint8_t y[16] = {0};
    uint8_t block[16];

    size_t i = 0;
    while (i + 16 <= aad_len) {
        memcpy(block, aad + i, 16);
        for (int j = 0; j < 16; j++) y[j] ^= block[j];
        gf128_mul(y, h);
        i += 16;
    }
    if (i < aad_len) {
        memset(block, 0, 16);
        memcpy(block, aad + i, aad_len - i);
        for (int j = 0; j < 16; j++) y[j] ^= block[j];
        gf128_mul(y, h);
    }

    i = 0;
    while (i + 16 <= ct_len) {
        memcpy(block, ct + i, 16);
        for (int j = 0; j < 16; j++) y[j] ^= block[j];
        gf128_mul(y, h);
        i += 16;
    }
    if (i < ct_len) {
        memset(block, 0, 16);
        memcpy(block, ct + i, ct_len - i);
        for (int j = 0; j < 16; j++) y[j] ^= block[j];
        gf128_mul(y, h);
    }

    uint64_t aad_bits = (uint64_t)aad_len * 8, ct_bits = (uint64_t)ct_len * 8;
    memset(block, 0, 16);
    for (int j = 0; j < 8; j++) {
        block[j] = (uint8_t)(aad_bits >> (56 - 8 * j));
        block[8 + j] = (uint8_t)(ct_bits >> (56 - 8 * j));
    }
    for (int j = 0; j < 16; j++) y[j] ^= block[j];
    gf128_mul(y, h);
    memcpy(out, y, 16);
}

/* Counter mode over the counter block, incrementing only the last 32 bits (as GCM requires). */
static void gcm_ctr(const sler_aes *a, uint8_t counter[16], const uint8_t *in, size_t len, uint8_t *out) {
    uint8_t ks[16];
    size_t i = 0;
    while (i < len) {
        sler_aes_encrypt_block(a, counter, ks);
        for (int j = 15; j >= 12; j--) {
            if (++counter[j] != 0) break;
        }
        size_t n = len - i < 16 ? len - i : 16;
        for (size_t j = 0; j < n; j++) out[i + j] = (uint8_t)(in[i + j] ^ ks[j]);
        i += n;
    }
}

/* J0 for a general IV: the fast path (96 bits) is IV || 0^31 || 1; any other length is hashed, per
 * the GCM specification, as GHASH over the padded IV and its bit length. Call sites in this tree use
 * a 96-bit IV, but a platform plugin may not, and quietly assuming 12 bytes would produce a tag that
 * verifies against nothing. */
static void gcm_j0(const uint8_t h[16], const uint8_t *iv, size_t ivlen, uint8_t j0[16]) {
    if (ivlen == 12) {
        memcpy(j0, iv, 12);
        j0[12] = 0; j0[13] = 0; j0[14] = 0; j0[15] = 1;
        return;
    }
    uint8_t y[16] = {0};
    uint8_t block[16];
    size_t i = 0;
    while (i + 16 <= ivlen) {
        memcpy(block, iv + i, 16);
        for (int j = 0; j < 16; j++) y[j] ^= block[j];
        gf128_mul(y, h);
        i += 16;
    }
    memset(block, 0, 16);
    if (i < ivlen) memcpy(block, iv + i, ivlen - i);
    for (int j = 0; j < 16; j++) y[j] ^= block[j];
    gf128_mul(y, h);

    uint64_t bits = (uint64_t)ivlen * 8;
    memset(block, 0, 16);
    for (int j = 0; j < 8; j++) block[8 + j] = (uint8_t)(bits >> (56 - 8 * j));
    for (int j = 0; j < 16; j++) y[j] ^= block[j];
    gf128_mul(y, h);
    memcpy(j0, y, 16);
}

void sler_aes_gcm_encrypt_iv(const sler_aes *a, const uint8_t *iv, size_t ivlen,
                             const uint8_t *aad, size_t aad_len,
                             const uint8_t *pt, size_t len, uint8_t *ct, uint8_t tag[16]) {
    uint8_t h[16] = {0};
    sler_aes_encrypt_block(a, h, h);          /* H = E(K, 0^128) */

    uint8_t j0[16];
    gcm_j0(h, iv, ivlen, j0);

    uint8_t counter[16];
    memcpy(counter, j0, 16);
    for (int j = 15; j >= 12; j--) {           /* counter starts at J0 + 1 */
        if (++counter[j] != 0) break;
    }
    gcm_ctr(a, counter, pt, len, ct);

    uint8_t s[16];
    ghash(h, aad, aad_len, ct, len, s);
    uint8_t ek[16];
    sler_aes_encrypt_block(a, j0, ek);
    for (int j = 0; j < 16; j++) tag[j] = (uint8_t)(s[j] ^ ek[j]);
}

int sler_aes_gcm_decrypt_iv(const sler_aes *a, const uint8_t *iv, size_t ivlen,
                            const uint8_t *aad, size_t aad_len,
                            const uint8_t *ct, size_t len, const uint8_t tag[16], uint8_t *pt) {
    uint8_t h[16] = {0};
    sler_aes_encrypt_block(a, h, h);
    uint8_t s[16];
    ghash(h, aad, aad_len, ct, len, s);

    uint8_t j0[16];
    gcm_j0(h, iv, ivlen, j0);
    uint8_t ek[16];
    sler_aes_encrypt_block(a, j0, ek);

    uint8_t diff = 0;
    for (int j = 0; j < 16; j++) diff |= (uint8_t)(s[j] ^ ek[j] ^ tag[j]);
    if (diff != 0) return -1;      /* authenticate before decrypting: no plaintext on a bad tag */

    uint8_t counter[16];
    memcpy(counter, j0, 16);
    for (int j = 15; j >= 12; j--) {
        if (++counter[j] != 0) break;
    }
    gcm_ctr(a, counter, ct, len, pt);
    return 0;
}

void sler_aes_gcm_encrypt(const sler_aes *a, const uint8_t iv[12], const uint8_t *aad, size_t aad_len,
                          const uint8_t *pt, size_t len, uint8_t *ct, uint8_t tag[16]) {
    sler_aes_gcm_encrypt_iv(a, iv, 12, aad, aad_len, pt, len, ct, tag);
}

int sler_aes_gcm_decrypt(const sler_aes *a, const uint8_t iv[12], const uint8_t *aad, size_t aad_len,
                         const uint8_t *ct, size_t len, const uint8_t tag[16], uint8_t *pt) {
    return sler_aes_gcm_decrypt_iv(a, iv, 12, aad, aad_len, ct, len, tag, pt);
}
