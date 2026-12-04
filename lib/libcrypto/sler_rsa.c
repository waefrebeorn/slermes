/* RSA PKCS#1 v1.5 signing with SHA-256, in C11.
 *
 * The tree signs exactly one thing with a private key today: RS256 JWTs for GCP service-account
 * auth (lib/libcrypto/crypto.c, crypto_rs256_sign_b64url). That needs three pieces and no more --
 * DER parsing of the key, modular exponentiation with the private exponent, and EMSA-PKCS1-v1_5
 * padding -- so this implements those, not an RSA library.
 *
 * The bignum layer is Montgomery multiplication over 64-bit limbs with 128-bit intermediates, CIOS
 * form. Keys up to 4096 bits. Verification is not implemented here: a signature this code produces
 * is checked against OpenSSL, which is a strictly better oracle than a second implementation of ours
 * agreeing with itself.
 */

#include "sler_rsa.h"

#include <stdlib.h>
#include <string.h>

#include "sler_b64.h"
#include "sler_der.h"
#ifdef SLER_RSA_TRACE
#include <stdio.h>
#define TRACE(...) fprintf(stderr, __VA_ARGS__)
#else
#define TRACE(...) ((void)0)
#endif

#include "sler_hash.h"

typedef unsigned __int128 u128;

#define RSA_MAX_LIMBS 64          /* 4096 bits */
#define RSA_MAX_BYTES (RSA_MAX_LIMBS * 8)

typedef struct {
    uint64_t d[RSA_MAX_LIMBS];
    int n;
} bn;

static void bn_trim(bn *a) {
    while (a->n > 0 && a->d[a->n - 1] == 0) a->n--;
}

static int bn_cmp(const bn *a, const bn *b) {
    if (a->n != b->n) return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--) {
        if (a->d[i] != b->d[i]) return a->d[i] < b->d[i] ? -1 : 1;
    }
    return 0;
}

static void bn_from_be(bn *a, const uint8_t *p, size_t len) {
    memset(a, 0, sizeof *a);
    /* skip leading zeroes; DER INTEGERs are signed and carry one when the top bit is set */
    while (len > 1 && p[0] == 0) {
        p++;
        len--;
    }
    int limbs = (int)((len + 7) / 8);
    a->n = limbs;
    for (size_t i = 0; i < len; i++) {
        size_t bit = (len - 1 - i) * 8;
        a->d[bit / 64] |= (uint64_t)p[i] << (bit % 64);
    }
    bn_trim(a);
}

static void bn_to_be(const bn *a, uint8_t *out, size_t len) {
    memset(out, 0, len);
    for (int i = 0; i < a->n; i++) {
        for (int b = 0; b < 8; b++) {
            uint8_t byte = (uint8_t)(a->d[i] >> (8 * b));
            size_t pos = len - 1 - ((size_t)i * 8 + (size_t)b);
            if (pos < len) out[pos] = byte;
        }
    }
}

/* CIOS Montgomery multiplication: z = x * y * R^-1 mod n, with R = 2^(64k). */
static void mont_mul(uint64_t *z, const uint64_t *x, const uint64_t *y, const uint64_t *n,
                     uint64_t n0inv, int k) {
    uint64_t t[RSA_MAX_LIMBS + 2] = {0};

    for (int i = 0; i < k; i++) {
        uint64_t c = 0;
        for (int j = 0; j < k; j++) {
            u128 s = (u128)t[j] + (u128)x[j] * y[i] + c;
            t[j] = (uint64_t)s;
            c = (uint64_t)(s >> 64);
        }
        u128 s = (u128)t[k] + c;
        t[k] = (uint64_t)s;
        t[k + 1] = (uint64_t)(s >> 64);

        uint64_t m = t[0] * n0inv;
        u128 s0 = (u128)t[0] + (u128)m * n[0];
        c = (uint64_t)(s0 >> 64);           /* t[0] + m*n[0] is 0 mod 2^64 by construction */
        for (int j = 1; j < k; j++) {
            u128 s1 = (u128)t[j] + (u128)m * n[j] + c;
            t[j - 1] = (uint64_t)s1;
            c = (uint64_t)(s1 >> 64);
        }
        u128 s2 = (u128)t[k] + c;
        t[k - 1] = (uint64_t)s2;
        c = (uint64_t)(s2 >> 64);
        t[k] = t[k + 1] + c;
    }

    /* conditional subtraction: the result is < 2n, so at most one subtraction is needed */
    if (t[k] != 0) {
        uint64_t borrow = 0;
        for (int j = 0; j < k; j++) {
            u128 s = (u128)t[j] - n[j] - borrow;
            z[j] = (uint64_t)s;
            borrow = (uint64_t)((s >> 64) & 1);
        }
    } else {
        int ge = 1;
        for (int j = k - 1; j >= 0; j--) {
            if (t[j] != n[j]) { ge = t[j] > n[j]; break; }
        }
        if (ge) {
            uint64_t borrow = 0;
            for (int j = 0; j < k; j++) {
                u128 s = (u128)t[j] - n[j] - borrow;
                z[j] = (uint64_t)s;
                borrow = (uint64_t)((s >> 64) & 1);
            }
        } else {
            memcpy(z, t, (size_t)k * sizeof(uint64_t));
        }
    }
}

/* -n[0]^-1 mod 2^64 by Newton iteration on the inverse. */
static uint64_t mont_n0inv(uint64_t n0) {
    uint64_t inv = 1;
    for (int i = 0; i < 6; i++) inv *= 2 - n0 * inv;
    return (uint64_t)0 - inv;
}

/* R^2 mod n = 2^(128k) mod n, by repeated doubling. */
static void mont_r2(uint64_t *r2, const uint64_t *n, int k) {
    memset(r2, 0, (size_t)k * sizeof(uint64_t));
    r2[0] = 1;
    for (int i = 0; i < 128 * k; i++) {
        uint64_t carry = 0;
        for (int j = 0; j < k; j++) {
            uint64_t next = r2[j] >> 63;
            r2[j] = (r2[j] << 1) | carry;
            carry = next;
        }
        int ge = (carry != 0);
        if (!ge) {
            ge = 1;
            for (int j = k - 1; j >= 0; j--) {
                if (r2[j] != n[j]) { ge = r2[j] > n[j]; break; }
            }
        }
        if (ge) {
            uint64_t borrow = 0;
            for (int j = 0; j < k; j++) {
                u128 s = (u128)r2[j] - n[j] - borrow;
                r2[j] = (uint64_t)s;
                borrow = (uint64_t)((s >> 64) & 1);
            }
        }
    }
}

static void bn_modexp(const bn *base, const bn *exp, const bn *mod, bn *out) {
    int k = mod->n;
    uint64_t n0inv = mont_n0inv(mod->d[0]);
    uint64_t r2[RSA_MAX_LIMBS];
    mont_r2(r2, mod->d, k);

    uint64_t bm[RSA_MAX_LIMBS] = {0}, acc[RSA_MAX_LIMBS] = {0}, tmp[RSA_MAX_LIMBS];
    mont_mul(bm, base->d, r2, mod->d, n0inv, k);       /* base into the Montgomery domain */

    uint64_t one[RSA_MAX_LIMBS] = {1};
    mont_mul(acc, one, r2, mod->d, n0inv, k);          /* R mod n */

    for (int i = exp->n * 64 - 1; i >= 0; i--) {
        mont_mul(tmp, acc, acc, mod->d, n0inv, k);
        memcpy(acc, tmp, (size_t)k * sizeof(uint64_t));
        if ((exp->d[i / 64] >> (i % 64)) & 1) {
            mont_mul(tmp, acc, bm, mod->d, n0inv, k);
            memcpy(acc, tmp, (size_t)k * sizeof(uint64_t));
        }
    }

    uint64_t one_out[RSA_MAX_LIMBS] = {0};
    one_out[0] = 1;
    mont_mul(out->d, acc, one_out, mod->d, n0inv, k);  /* out of the Montgomery domain */
    out->n = k;
    bn_trim(out);
}

/* DER walking lives in sler_der.c so certificates and keys share one parser. */

/* Parse either a PKCS#1 RSAPrivateKey or a PKCS#8 PrivateKeyInfo holding one.
 *
 * The two are distinguished by the tag that follows the version INTEGER: PKCS#1 continues with the
 * modulus INTEGER, PKCS#8 with an AlgorithmIdentifier SEQUENCE. Deciding on the version INTEGER
 * alone sends every PKCS#8 key down the PKCS#1 path, where it fails on the SEQUENCE. */
static int rsa_parse_key(const uint8_t *der_bytes, size_t len, bn *n, bn *e, bn *d) {
    der outer = { der_bytes, len };
    const uint8_t *body;
    size_t body_len;
    if (der_expect(&outer, DER_SEQUENCE, &body, &body_len) != 0) return -1;

    der seq = { body, body_len };
    const uint8_t *field;
    size_t field_len;
    uint8_t tag;

    if (der_read_tlv(&seq, &tag, &field, &field_len) != 0) return -1;
    if (tag != DER_INTEGER) return -1;            /* version */

    der after_version = seq;
    if (der_read_tlv(&seq, &tag, &field, &field_len) != 0) return -1;

    if (tag == DER_SEQUENCE) {
        /* PKCS#8: the SEQUENCE just consumed was the AlgorithmIdentifier; the key is the OCTET
         * STRING after it, itself a DER-encoded RSAPrivateKey. */
        (void)after_version;
        if (der_expect(&seq, DER_OCTET_STRING, &field, &field_len) != 0) return -1;
        return rsa_parse_key(field, field_len, n, e, d);
    }

    if (tag != DER_INTEGER) return -1;
    bn_from_be(n, field, field_len);
    if (der_expect(&seq, DER_INTEGER, &field, &field_len) != 0) return -1;
    bn_from_be(e, field, field_len);
    if (der_expect(&seq, DER_INTEGER, &field, &field_len) != 0) return -1;
    bn_from_be(d, field, field_len);
    return 0;
}

/* ---------------------------------------------------------------- PKCS#1 v1.5 */

int sler_rs256_sign(const char *pem_key, const uint8_t *msg, size_t msg_len,
                    uint8_t *sig, size_t *sig_len) {
    if (!pem_key || !msg || !sig || !sig_len) return -1;

    uint8_t *der_bytes = NULL;
    size_t der_len = 0;
    const char *label = strstr(pem_key, "BEGIN PRIVATE KEY") ? "PRIVATE KEY" : "RSA PRIVATE KEY";
    TRACE("label=%s|", label);
    if (sler_pem_extract(pem_key, label, &der_bytes, &der_len) != 0) { TRACE("pem failed|"); return -1; }
    TRACE("der_len=%zu|", der_len);

    bn n, e, d;
    int rc = rsa_parse_key(der_bytes, der_len, &n, &e, &d);
    TRACE("parse rc=%d limbs n=%d e=%d d=%d|", rc, n.n, e.n, d.n);
    free(der_bytes);
    if (rc != 0) return -1;

    int k = n.n * 8;      /* modulus length in bytes: n.n is already trimmed to whole limbs */
    if (k <= 0 || k > RSA_MAX_BYTES) return -1;
    /* trimming above means k is a multiple of 8; the accurate size comes from the top byte */
    uint8_t n_bytes[RSA_MAX_BYTES];
    bn_to_be(&n, n_bytes, (size_t)k);
    while (k > 0 && n_bytes[(size_t)k - 1] == 0) k--;

    TRACE("k=%d sigcap=%zu|", k, *sig_len);
    if (*sig_len < (size_t)k) return -1;

    /* DigestInfo for SHA-256 (RFC 8017 A.2.4), then EMSA-PKCS1-v1_5. */
    static const uint8_t sha256_prefix[19] = {
        0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01,
        0x05, 0x00, 0x04, 0x20
    };
    size_t t_len = sizeof sha256_prefix + 32;
    if ((size_t)k < t_len + 11) return -1;

    uint8_t em[RSA_MAX_BYTES];
    memset(em, 0, (size_t)k);
    em[0] = 0x00;
    em[1] = 0x01;
    size_t ps_len = (size_t)k - t_len - 3;
    memset(em + 2, 0xff, ps_len);
    em[2 + ps_len] = 0x00;
    memcpy(em + 3 + ps_len, sha256_prefix, sizeof sha256_prefix);
    sler_sha256(msg, msg_len, em + 3 + ps_len + sizeof sha256_prefix);

    bn m, s;
    bn_from_be(&m, em, (size_t)k);
    if (bn_cmp(&m, &n) >= 0) return -1;
    bn_modexp(&m, &d, &n, &s);
    bn_to_be(&s, sig, (size_t)k);
    *sig_len = (size_t)k;

    /* The private key must not linger in the stack frames that used it. */
    memset(&d, 0, sizeof d);
    memset(em, 0, sizeof em);
    return 0;
}

/* ---------------------------------------------------------------- verification */

/* RSASSA-PKCS1-v1_5 verification: s = sig^e mod n, then check the encoded message byte for byte
 * against EMSA-PKCS1-v1_5 of the hash. Only the padding bytes are compared loosely -- the DigestInfo
 * prefix, the hash and the leading 00 01 are exact, because a loose comparison here is how signature
 * forgeries get in. */
int sler_rsa_verify_pkcs1(const uint8_t *n_be, size_t n_len, const uint8_t *e_be, size_t e_len,
                          const uint8_t *hash, size_t hash_len, const uint8_t *digest_info,
                          size_t digest_info_len, const uint8_t *sig, size_t sig_len) {
    if (!n_be || !e_be || !hash || !digest_info || !sig) return -1;

    /* DER INTEGERs carry a leading zero when the top bit is set; the modulus size for comparison is
     * the value's own size, not the encoding's. */
    while (n_len > 1 && n_be[0] == 0) { n_be++; n_len--; }
    while (e_len > 1 && e_be[0] == 0) { e_be++; e_len--; }

    if (sig_len != n_len) return -1;

    bn n, e, s;
    bn_from_be(&n, n_be, n_len);
    bn_from_be(&e, e_be, e_len);
    bn_from_be(&s, sig, sig_len);
    if (bn_cmp(&s, &n) >= 0) return -1;      /* not reduced: not a signature */

    bn m;
    bn_modexp(&s, &e, &n, &m);

    uint8_t em[RSA_MAX_BYTES];
    if (n_len > sizeof em) return -1;
    bn_to_be(&m, em, n_len);

    /* 0x00 0x01 0xff..0xff 0x00 T */
    if (em[0] != 0x00 || em[1] != 0x01) return -1;
    size_t pad_end = 2;
    while (pad_end < n_len && em[pad_end] == 0xff) pad_end++;
    if (pad_end < 10 || pad_end >= n_len) return -1;   /* at least 8 bytes of padding */
    if (em[pad_end] != 0x00) return -1;

    const uint8_t *t = em + pad_end + 1;
    size_t t_len = n_len - pad_end - 1;
    if (t_len != digest_info_len + hash_len) return -1;
    if (memcmp(t, digest_info, digest_info_len) != 0) return -1;
    if (memcmp(t + digest_info_len, hash, hash_len) != 0) return -1;
    return 0;
}
