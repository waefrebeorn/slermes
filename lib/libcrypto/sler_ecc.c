/* ECDSA verification over P-256 and P-384.
 *
 * Why this exists: 40 of the 120 roots in the Mozilla CA bundle, and most leaf certificates on the
 * public web, sign with ECDSA. A verifier that can only check RSA is a verifier for a shrinking
 * fraction of the internet.
 *
 * The arithmetic is Montgomery multiplication over the field prime, reused from the same CIOS
 * construction the RSA code uses (64-bit limbs, 128-bit intermediates). Points are held in Jacobian
 * coordinates so a scalar multiplication never needs a field inversion until the end.
 *
 * Correctness argument, in the order the tests apply it:
 *   - the curve parameters are the published ones, parsed from the hex strings they are published as;
 *   - a key is rejected unless y^2 = x^3 - 3x + b mod p;
 *   - a real certificate verifies only if the whole chain of arithmetic is right, and no
 *     implementation error survives contact with 40 independent certificates.
 */

#include "sler_ecc.h"

#include <string.h>

#include "sler_der.h"

typedef unsigned __int128 u128;

#define EC_MAX_LIMBS 9      /* 576 bits: P-521 needs 521 */
#define EC_MAX_BYTES 66

/* ---------------------------------------------------------------- Montgomery arithmetic */

typedef struct {
    uint64_t n[EC_MAX_LIMBS];
    uint64_t n0inv;
    uint64_t r2[EC_MAX_LIMBS];
    int k;
} mont_ctx;

static void mont_mul(uint64_t *z, const uint64_t *x, const uint64_t *y, const mont_ctx *c) {
    const int k = c->k;
    uint64_t t[EC_MAX_LIMBS + 2];
    memset(t, 0, sizeof t);

    for (int i = 0; i < k; i++) {
        uint64_t carry = 0;
        for (int j = 0; j < k; j++) {
            u128 s = (u128)t[j] + (u128)x[j] * y[i] + carry;
            t[j] = (uint64_t)s;
            carry = (uint64_t)(s >> 64);
        }
        u128 s = (u128)t[k] + carry;
        t[k] = (uint64_t)s;
        t[k + 1] = (uint64_t)(s >> 64);

        uint64_t m = t[0] * c->n0inv;
        u128 s0 = (u128)t[0] + (u128)m * c->n[0];
        carry = (uint64_t)(s0 >> 64);
        for (int j = 1; j < k; j++) {
            u128 s1 = (u128)t[j] + (u128)m * c->n[j] + carry;
            t[j - 1] = (uint64_t)s1;
            carry = (uint64_t)(s1 >> 64);
        }
        u128 s2 = (u128)t[k] + carry;
        t[k - 1] = (uint64_t)s2;
        carry = (uint64_t)(s2 >> 64);
        t[k] = t[k + 1] + carry;
    }

    if (t[k] != 0) {
        uint64_t borrow = 0;
        for (int j = 0; j < k; j++) {
            u128 s = (u128)t[j] - c->n[j] - borrow;
            z[j] = (uint64_t)s;
            borrow = (uint64_t)((s >> 64) & 1);
        }
    } else {
        int ge = 1;
        for (int j = k - 1; j >= 0; j--) {
            if (t[j] != c->n[j]) {
                ge = t[j] > c->n[j];
                break;
            }
        }
        if (ge) {
            uint64_t borrow = 0;
            for (int j = 0; j < k; j++) {
                u128 s = (u128)t[j] - c->n[j] - borrow;
                z[j] = (uint64_t)s;
                borrow = (uint64_t)((s >> 64) & 1);
            }
        } else {
            memcpy(z, t, (size_t)k * sizeof(uint64_t));
        }
    }
}

static uint64_t mont_n0inv(uint64_t n0) {
    uint64_t inv = 1;
    for (int i = 0; i < 6; i++) inv *= 2 - n0 * inv;
    return (uint64_t)0 - inv;
}

/* r2 = 2^(128k) mod n, by repeated doubling with a conditional subtraction each step. */
static void mont_r2(uint64_t *r2, const mont_ctx *c) {
    const int k = c->k;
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
                if (r2[j] != c->n[j]) {
                    ge = r2[j] > c->n[j];
                    break;
                }
            }
        }
        if (ge) {
            uint64_t borrow = 0;
            for (int j = 0; j < k; j++) {
                u128 s = (u128)r2[j] - c->n[j] - borrow;
                r2[j] = (uint64_t)s;
                borrow = (uint64_t)((s >> 64) & 1);
            }
        }
    }
}

static void mont_init(mont_ctx *c, const uint64_t *n, int k) {
    memset(c, 0, sizeof *c);
    memcpy(c->n, n, (size_t)k * sizeof(uint64_t));
    c->k = k;
    c->n0inv = mont_n0inv(n[0]);
    mont_r2(c->r2, c);
}

static void fe_to_mont(uint64_t *out, const uint64_t *a, const mont_ctx *c) {
    mont_mul(out, a, c->r2, c);
}

static void fe_from_mont(uint64_t *out, const uint64_t *a, const mont_ctx *c) {
    uint64_t one[EC_MAX_LIMBS] = {0};
    one[0] = 1;
    mont_mul(out, a, one, c);
}

static int limb_cmp(const uint64_t *a, const uint64_t *b, int k) {
    for (int i = k - 1; i >= 0; i--) {
        if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
    }
    return 0;
}

static int limbs_zero(const uint64_t *a, int k) {
    for (int i = 0; i < k; i++) if (a[i]) return 0;
    return 1;
}

static void fe_add(uint64_t *z, const uint64_t *a, const uint64_t *b, const mont_ctx *c) {
    const int k = c->k;
    uint64_t t[EC_MAX_LIMBS];
    uint64_t carry = 0;
    for (int i = 0; i < k; i++) {
        u128 s = (u128)a[i] + b[i] + carry;
        t[i] = (uint64_t)s;
        carry = (uint64_t)(s >> 64);
    }
    if (carry || limb_cmp(t, c->n, k) >= 0) {
        uint64_t borrow = 0;
        for (int i = 0; i < k; i++) {
            u128 s = (u128)t[i] - c->n[i] - borrow;
            z[i] = (uint64_t)s;
            borrow = (uint64_t)((s >> 64) & 1);
        }
    } else {
        memcpy(z, t, (size_t)k * sizeof(uint64_t));
    }
}

static void fe_sub(uint64_t *z, const uint64_t *a, const uint64_t *b, const mont_ctx *c) {
    const int k = c->k;
    uint64_t t[EC_MAX_LIMBS];
    uint64_t borrow = 0;
    for (int i = 0; i < k; i++) {
        u128 s = (u128)a[i] - b[i] - borrow;
        t[i] = (uint64_t)s;
        borrow = (uint64_t)((s >> 64) & 1);
    }
    if (borrow) {
        uint64_t carry = 0;
        for (int i = 0; i < k; i++) {
            u128 s = (u128)t[i] + c->n[i] + carry;
            z[i] = (uint64_t)s;
            carry = (uint64_t)(s >> 64);
        }
    } else {
        memcpy(z, t, (size_t)k * sizeof(uint64_t));
    }
}

static void fe_mul(uint64_t *z, const uint64_t *a, const uint64_t *b, const mont_ctx *c) {
    mont_mul(z, a, b, c);
}

static void fe_sqr(uint64_t *z, const uint64_t *a, const mont_ctx *c) {
    mont_mul(z, a, a, c);
}

/* a^(n-2) mod n, which is the inverse for the prime moduli used here. */
static void fe_inv(uint64_t *out, const uint64_t *a, const mont_ctx *c) {
    uint64_t e[EC_MAX_LIMBS];
    uint64_t borrow = 2;
    for (int i = 0; i < c->k; i++) {
        u128 s = (u128)c->n[i] - borrow;
        e[i] = (uint64_t)s;
        borrow = (uint64_t)((s >> 64) & 1);
    }

    uint64_t result[EC_MAX_LIMBS] = {0};
    result[0] = 1;
    fe_to_mont(result, result, c);

    uint64_t base[EC_MAX_LIMBS];
    memcpy(base, a, (size_t)c->k * sizeof(uint64_t));

    for (int i = 64 * c->k - 1; i >= 0; i--) {
        fe_sqr(result, result, c);
        if ((e[i / 64] >> (i % 64)) & 1) fe_mul(result, result, base, c);
    }
    memcpy(out, result, (size_t)c->k * sizeof(uint64_t));
}

/* ---------------------------------------------------------------- curves */

typedef struct {
    int k;                              /* limbs */
    int coord_bytes;
    const char *id;
    const char *p, *b, *gx, *gy, *n;
} ec_params;

static const ec_params CURVE_P256 = {
    4, 32, "P-256",
    "ffffffff00000001000000000000000000000000ffffffffffffffffffffffff",
    "5ac635d8aa3a93e7b3ebbd55769886bc651d06b0cc53b0f63bce3c3e27d2604b",
    "6b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296",
    "4fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5",
    "ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551",
};

static const ec_params CURVE_P384 = {
    6, 48, "P-384",
    "fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffeffffffff0000000000000000ffffffff",
    "b3312fa7e23ee7e4988e056be3f82d19181d9c6efe8141120314088f5013875ac656398d8a2ed19d2a85c8edd3ec2aef",
    "aa87ca22be8b05378eb1c71ef320ad746e1d3b628ba79b9859f741e082542a385502f25dbf55296c3a545e3872760ab7",
    "3617de4a96262c6f5d9e98bf9292dc29f8f41dbd289a147ce9da3113b5f0b8c00a60b1ce1d7e819d7a431d7c90ea0e5f",
    "ffffffffffffffffffffffffffffffffffffffffffffffffc7634d81f4372ddf581a0db248b0a77aecec196accc52973",
};

static const ec_params CURVE_P521 = {
    9, 66, "P-521",
    "01ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff",
    "0051953eb9618e1c9a1f929a21a0b68540eea2da725b99b315f3b8b489918ef109e156193951ec7e937b1652c0bd3bb1bf073573df883d2c34f1ef451fd46b503f00",
    "00c6858e06b70404e9cd9e3ecb662395b4429c648139053fb521f828af606b4d3dbaa14b5e77efe75928fe1dc127a2ffa8de3348b3c1856a429bf97e7e31c2e5bd66",
    "011839296a789a3bc0045c8a5fb42c7d1bd998f54449579b446817afbd17273e662c97ee72995ef42640c550b9013fad0761353c7086a272c24088be94769fd16650",
    "01fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffa51868783bf2f966b7fcc0148f709a5d03bb5c9b8899c47aebb6fb71e91386409",
};

typedef struct {
    const ec_params *par;
    mont_ctx fp;        /* mod p, for coordinates */
    mont_ctx sc;        /* mod n, for scalars */
    uint64_t b[EC_MAX_LIMBS];
    uint64_t gx[EC_MAX_LIMBS], gy[EC_MAX_LIMBS];
    int ready;
} ec_curve_ctx;

static ec_curve_ctx g_p256, g_p384, g_p521;

static int hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Big-endian hex into little-endian 64-bit limbs. Parsing the published text, rather than holding a
 * hand-transcribed limb array, is what keeps the parameters honest. */
static int limbs_from_hex(uint64_t *out, const char *hex, int k) {
    size_t len = strlen(hex);
    if ((int)len > k * 16) return -1;
    memset(out, 0, (size_t)k * sizeof(uint64_t));
    for (size_t i = 0; i < len; i++) {
        int nib = hex_nibble(hex[len - 1 - i]);
        if (nib < 0) return -1;
        size_t bit = i * 4;
        out[bit / 64] |= (uint64_t)nib << (bit % 64);
    }
    return 0;
}

static int curve_ctx_init(ec_curve_ctx *ctx, const ec_params *par) {
    const int k = par->k;
    uint64_t p[EC_MAX_LIMBS], n[EC_MAX_LIMBS], b[EC_MAX_LIMBS];
    if (limbs_from_hex(p, par->p, k) || limbs_from_hex(n, par->n, k) ||
        limbs_from_hex(b, par->b, k) || limbs_from_hex(ctx->gx, par->gx, k) ||
        limbs_from_hex(ctx->gy, par->gy, k)) {
        return -1;
    }
    ctx->par = par;
    mont_init(&ctx->fp, p, k);
    mont_init(&ctx->sc, n, k);
    fe_to_mont(ctx->b, b, &ctx->fp);
    fe_to_mont(ctx->gx, ctx->gx, &ctx->fp);
    fe_to_mont(ctx->gy, ctx->gy, &ctx->fp);
    ctx->ready = 1;
    return 0;
}

static ec_curve_ctx *curve_ctx(sler_ec_curve curve) {
    if (curve == SLER_EC_P256) {
        if (!g_p256.ready && curve_ctx_init(&g_p256, &CURVE_P256) != 0) return NULL;
        return &g_p256;
    }
    if (curve == SLER_EC_P384) {
        if (!g_p384.ready && curve_ctx_init(&g_p384, &CURVE_P384) != 0) return NULL;
        return &g_p384;
    }
    if (curve == SLER_EC_P521) {
        if (!g_p521.ready && curve_ctx_init(&g_p521, &CURVE_P521) != 0) return NULL;
        return &g_p521;
    }
    return NULL;
}

sler_ec_curve sler_ec_curve_from_oid(const char *oid) {
    if (!oid) return SLER_EC_UNKNOWN;
    if (strcmp(oid, "1.2.840.10045.3.1.7") == 0) return SLER_EC_P256;
    if (strcmp(oid, "1.3.132.0.34") == 0) return SLER_EC_P384;
    if (strcmp(oid, "1.3.132.0.35") == 0) return SLER_EC_P521;
    return SLER_EC_UNKNOWN;
}

int sler_ec_coord_len(sler_ec_curve curve) {
    if (curve == SLER_EC_P256) return 32;
    if (curve == SLER_EC_P384) return 48;
    if (curve == SLER_EC_P521) return 66;
    return 0;
}

/* ---------------------------------------------------------------- points */

typedef struct {
    uint64_t x[EC_MAX_LIMBS], y[EC_MAX_LIMBS], z[EC_MAX_LIMBS];
} ec_point;      /* Jacobian; z == 0 is the point at infinity */

static void point_infinity(ec_point *p) {
    memset(p, 0, sizeof *p);
}

static int point_is_infinity(const ec_point *p, int k) {
    return limbs_zero(p->z, k);
}

static void point_double(ec_point *r, const ec_point *p, const ec_curve_ctx *c) {
    const mont_ctx *f = &c->fp;
    const int k = f->k;

    if (point_is_infinity(p, k)) {
        point_infinity(r);
        return;
    }

    uint64_t XX[EC_MAX_LIMBS], YY[EC_MAX_LIMBS], YYYY[EC_MAX_LIMBS], ZZ[EC_MAX_LIMBS];
    uint64_t t1[EC_MAX_LIMBS], t2[EC_MAX_LIMBS], S[EC_MAX_LIMBS], M[EC_MAX_LIMBS];

    fe_sqr(XX, p->x, f);
    fe_sqr(YY, p->y, f);
    fe_sqr(YYYY, YY, f);
    fe_sqr(ZZ, p->z, f);

    fe_add(t1, p->x, YY, f);
    fe_sqr(t1, t1, f);
    fe_sub(t1, t1, XX, f);
    fe_sub(t1, t1, YYYY, f);
    fe_add(S, t1, t1, f);              /* S = 4XY^2 */

    /* M = 3X^2 + aZ^4, with a = -3 for both curves: 3(X^2 - Z^4) */
    fe_sqr(t2, ZZ, f);
    fe_sub(t2, XX, t2, f);
    fe_add(t1, t2, t2, f);
    fe_add(M, t1, t2, f);

    uint64_t X3[EC_MAX_LIMBS], Y3[EC_MAX_LIMBS], Z3[EC_MAX_LIMBS];
    fe_sqr(t1, M, f);
    fe_add(t2, S, S, f);
    fe_sub(X3, t1, t2, f);

    fe_sub(t1, S, X3, f);
    fe_mul(t1, M, t1, f);
    uint64_t y8[EC_MAX_LIMBS];
    fe_add(y8, YYYY, YYYY, f);
    fe_add(y8, y8, y8, f);
    fe_add(y8, y8, y8, f);
    fe_sub(Y3, t1, y8, f);

    fe_add(t1, p->y, p->z, f);
    fe_sqr(t1, t1, f);
    fe_sub(t1, t1, YY, f);
    fe_sub(Z3, t1, ZZ, f);

    memcpy(r->x, X3, (size_t)k * sizeof(uint64_t));
    memcpy(r->y, Y3, (size_t)k * sizeof(uint64_t));
    memcpy(r->z, Z3, (size_t)k * sizeof(uint64_t));
}

static void point_add(ec_point *r, const ec_point *p, const ec_point *q, const ec_curve_ctx *c) {
    const mont_ctx *f = &c->fp;
    const int k = f->k;

    if (point_is_infinity(p, k)) {
        *r = *q;
        return;
    }
    if (point_is_infinity(q, k)) {
        *r = *p;
        return;
    }

    uint64_t Z1Z1[EC_MAX_LIMBS], Z2Z2[EC_MAX_LIMBS], U1[EC_MAX_LIMBS], U2[EC_MAX_LIMBS];
    uint64_t S1[EC_MAX_LIMBS], S2[EC_MAX_LIMBS], H[EC_MAX_LIMBS], R[EC_MAX_LIMBS];
    uint64_t t1[EC_MAX_LIMBS], t2[EC_MAX_LIMBS];

    fe_sqr(Z1Z1, p->z, f);
    fe_sqr(Z2Z2, q->z, f);
    fe_mul(U1, p->x, Z2Z2, f);
    fe_mul(U2, q->x, Z1Z1, f);
    fe_mul(S1, p->y, q->z, f);
    fe_mul(S1, S1, Z2Z2, f);
    fe_mul(S2, q->y, p->z, f);
    fe_mul(S2, S2, Z1Z1, f);

    fe_sub(H, U2, U1, f);
    if (limbs_zero(H, k)) {
        fe_sub(t1, S2, S1, f);
        if (limbs_zero(t1, k)) {
            point_double(r, p, c);     /* same point; the chord is the tangent */
            return;
        }
        point_infinity(r);             /* opposite points */
        return;
    }

    fe_sub(R, S2, S1, f);
    fe_add(R, R, R, f);

    uint64_t I[EC_MAX_LIMBS], J[EC_MAX_LIMBS], V[EC_MAX_LIMBS];
    fe_add(t1, H, H, f);
    fe_sqr(I, t1, f);
    fe_mul(J, H, I, f);
    fe_mul(V, U1, I, f);

    uint64_t X3[EC_MAX_LIMBS], Y3[EC_MAX_LIMBS], Z3[EC_MAX_LIMBS];
    fe_sqr(t1, R, f);
    fe_sub(t1, t1, J, f);
    fe_add(t2, V, V, f);
    fe_sub(X3, t1, t2, f);

    fe_sub(t1, V, X3, f);
    fe_mul(t1, R, t1, f);
    fe_mul(t2, S1, J, f);
    fe_add(t2, t2, t2, f);
    fe_sub(Y3, t1, t2, f);

    fe_add(t1, p->z, q->z, f);
    fe_sqr(t1, t1, f);
    fe_sub(t1, t1, Z1Z1, f);
    fe_sub(t1, t1, Z2Z2, f);
    fe_mul(Z3, t1, H, f);

    memcpy(r->x, X3, (size_t)k * sizeof(uint64_t));
    memcpy(r->y, Y3, (size_t)k * sizeof(uint64_t));
    memcpy(r->z, Z3, (size_t)k * sizeof(uint64_t));
}

/* k * p, left to right. Not constant time: this verifies public data, and the branch-free machinery
 * that signing would need is not present until there is a signer. */
static void point_mul(ec_point *r, const uint64_t *k, const ec_point *p, const ec_curve_ctx *c) {
    ec_point acc, base;
    point_infinity(&acc);
    base = *p;

    for (int i = 64 * c->fp.k - 1; i >= 0; i--) {
        point_double(&acc, &acc, c);
        if ((k[i / 64] >> (i % 64)) & 1) point_add(&acc, &acc, &base, c);
    }
    *r = acc;
}

/* ---------------------------------------------------------------- verification */

static int point_on_curve(const ec_point *p, const ec_curve_ctx *c) {
    const mont_ctx *f = &c->fp;
    uint64_t lhs[EC_MAX_LIMBS], rhs[EC_MAX_LIMBS], t[EC_MAX_LIMBS];

    fe_sqr(lhs, p->y, f);
    fe_sqr(rhs, p->x, f);
    fe_mul(rhs, rhs, p->x, f);

    /* x^3 - 3x: a = -3 */
    uint64_t three_x[EC_MAX_LIMBS];
    fe_add(three_x, p->x, p->x, f);
    fe_add(three_x, three_x, p->x, f);
    fe_sub(rhs, rhs, three_x, f);
    fe_add(rhs, rhs, c->b, f);

    (void)t;
    return limb_cmp(lhs, rhs, f->k) == 0;
}

static int be_to_limbs(uint64_t *out, const uint8_t *be, size_t len, int k, int *too_long) {
    if ((int)len > k * 8) {
        if (too_long) *too_long = 1;
        return -1;
    }
    memset(out, 0, (size_t)k * sizeof(uint64_t));
    for (size_t i = 0; i < len; i++) {
        size_t bit = (len - 1 - i) * 8;
        out[bit / 64] |= (uint64_t)be[i] << (bit % 64);
    }
    return 0;
}

/* DER SEQUENCE { INTEGER r, INTEGER s } */
static int parse_sig(const uint8_t *sig, size_t sig_len, uint8_t *r, size_t *r_len,
                     uint8_t *s, size_t *s_len) {
    der d = { sig, sig_len };
    uint8_t tag;
    const uint8_t *body;
    size_t body_len;

    if (der_read_tlv(&d, &tag, &body, &body_len) != 0 || tag != DER_SEQUENCE) return -1;

    der inner = { body, body_len };

    if (der_read_tlv(&inner, &tag, &body, &body_len) != 0 || tag != DER_INTEGER) return -1;
    while (body_len > 1 && body[0] == 0) {
        body++;
        body_len--;
    }
    if (body_len > 72) return -1;    /* P-521 integers are 66 bytes */
    memcpy(r, body, body_len);
    *r_len = body_len;

    if (der_read_tlv(&inner, &tag, &body, &body_len) != 0 || tag != DER_INTEGER) return -1;
    while (body_len > 1 && body[0] == 0) {
        body++;
        body_len--;
    }
    if (body_len > 72) return -1;
    memcpy(s, body, body_len);
    *s_len = body_len;
    return 0;
}

int sler_ecdsa_verify_point(sler_ec_curve curve_id, const uint8_t *point, size_t point_len,
                            const uint8_t *hash, size_t hash_len,
                            const uint8_t *sig, size_t sig_len) {
    int coord = sler_ec_coord_len(curve_id);
    if (coord == 0 || !point || !hash || !sig) return -1;
    if (point_len != (size_t)(1 + 2 * coord) || point[0] != 0x04) return -1;
    return sler_ecdsa_verify(curve_id, point + 1, (size_t)coord, point + 1 + coord, (size_t)coord,
                             hash, hash_len, sig, sig_len);
}

int sler_ecdsa_verify(sler_ec_curve curve_id,
                      const uint8_t *qx, size_t qx_len,
                      const uint8_t *qy, size_t qy_len,
                      const uint8_t *hash, size_t hash_len,
                      const uint8_t *sig, size_t sig_len) {
    ec_curve_ctx *c = curve_ctx(curve_id);
    if (!c || !qx || !qy || !hash || !sig) return -1;

    const int k = c->fp.k;
    const int coord = c->par->coord_bytes;

    uint8_t r_be[72], s_be[72];
    size_t r_len = 0, s_len = 0;
    if (parse_sig(sig, sig_len, r_be, &r_len, s_be, &s_len) != 0) return -1;
    if (r_len > (size_t)coord || s_len > (size_t)coord) return 0;

    /* the public key must lie on the curve; a key off the curve can verify garbage */
    ec_point q;
    int too_long = 0;
    if (be_to_limbs(q.x, qx, qx_len, k, &too_long) || be_to_limbs(q.y, qy, qy_len, k, &too_long))
        return -1;
    if (too_long || limb_cmp(q.x, c->fp.n, k) >= 0 || limb_cmp(q.y, c->fp.n, k) >= 0) return 0;
    q.z[0] = 1;
    for (int i = 1; i < k; i++) q.z[i] = 0;

    fe_to_mont(q.x, q.x, &c->fp);
    fe_to_mont(q.y, q.y, &c->fp);
    fe_to_mont(q.z, q.z, &c->fp);
    if (!point_on_curve(&q, c)) return 0;

    uint64_t r[EC_MAX_LIMBS], s[EC_MAX_LIMBS];
    if (be_to_limbs(r, r_be, r_len, k, NULL) || be_to_limbs(s, s_be, s_len, k, NULL)) return -1;
    if (limbs_zero(r, k) || limbs_zero(s, k)) return 0;
    if (limb_cmp(r, c->sc.n, k) >= 0 || limb_cmp(s, c->sc.n, k) >= 0) return 0;

    /* e = leftmost min(hash_len, coord) bytes of the digest, as an integer */
    size_t e_len = hash_len < (size_t)coord ? hash_len : (size_t)coord;
    uint64_t e[EC_MAX_LIMBS];
    if (be_to_limbs(e, hash, e_len, k, NULL)) return -1;

    /* w = s^-1 mod n; u1 = e*w mod n; u2 = r*w mod n */
    uint64_t s_mont[EC_MAX_LIMBS], w[EC_MAX_LIMBS];
    fe_to_mont(s_mont, s, &c->sc);
    fe_inv(w, s_mont, &c->sc);

    uint64_t e_mont[EC_MAX_LIMBS], r_mont[EC_MAX_LIMBS];
    fe_to_mont(e_mont, e, &c->sc);
    fe_to_mont(r_mont, r, &c->sc);

    uint64_t u1[EC_MAX_LIMBS], u2[EC_MAX_LIMBS];
    fe_mul(u1, e_mont, w, &c->sc);
    fe_mul(u2, r_mont, w, &c->sc);
    fe_from_mont(u1, u1, &c->sc);
    fe_from_mont(u2, u2, &c->sc);

    ec_point g, u1g, u2q, sum;
    memcpy(g.x, c->gx, (size_t)k * sizeof(uint64_t));
    memcpy(g.y, c->gy, (size_t)k * sizeof(uint64_t));
    memset(g.z, 0, sizeof g.z);
    g.z[0] = 1;
    fe_to_mont(g.z, g.z, &c->fp);

    point_mul(&u1g, u1, &g, c);
    point_mul(&u2q, u2, &q, c);
    point_add(&sum, &u1g, &u2q, c);

    if (point_is_infinity(&sum, k)) return 0;

    /* affine x = X / Z^2, then reduce mod n and compare with r */
    uint64_t zinv[EC_MAX_LIMBS], zinv2[EC_MAX_LIMBS], x_aff[EC_MAX_LIMBS], x_norm[EC_MAX_LIMBS];
    fe_inv(zinv, sum.z, &c->fp);
    fe_sqr(zinv2, zinv, &c->fp);
    fe_mul(x_aff, sum.x, zinv2, &c->fp);
    fe_from_mont(x_aff, x_aff, &c->fp);

    uint64_t x_mont_n[EC_MAX_LIMBS];
    fe_to_mont(x_mont_n, x_aff, &c->sc);
    fe_from_mont(x_norm, x_mont_n, &c->sc);

    return limb_cmp(x_norm, r, k) == 0 ? 1 : 0;
}
