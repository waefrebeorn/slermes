/* The OpenSSL entry points, implemented over our own primitives.
 *
 * These are compiled against the REAL OpenSSL headers on purpose. The types the tree touches are
 * either opaque (EVP_MD_CTX, EVP_CIPHER_CTX, EVP_MD, EVP_CIPHER) or plain storage (SHA256_CTX,
 * SHA_CTX, MD5_CTX), so matching their declarations exactly and providing the definitions is enough
 * for every call site to keep working untouched -- no header shadowing, no call-site churn.
 *
 * For the storage types the only contract is size: our own context must fit inside the struct the
 * caller allocated, and that is asserted below rather than assumed.
 *
 * The conventions matter more than the arithmetic: call sites test `!= 1` for success, hand a NULL
 * output pointer to Update to add GCM associated data, and set the expected tag between Update and
 * Final. Those are honoured exactly.
 */

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/md5.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

#include <stdlib.h>
#include <string.h>

#include "sler_aes.h"
#include "sler_hash.h"
#include "sler_rand.h"

/* ---------------------------------------------------------------- digests */

enum { MD_SHA256 = 1, MD_SHA1, MD_MD5 };

struct evp_md_st {
    int id;
    int size;
};

static const EVP_MD md_sha256 = { MD_SHA256, 32 };
static const EVP_MD md_sha1 = { MD_SHA1, 20 };
static const EVP_MD md_md5 = { MD_MD5, 16 };

const EVP_MD *EVP_sha256(void) { return &md_sha256; }
const EVP_MD *EVP_sha1(void) { return &md_sha1; }
const EVP_MD *EVP_md5(void) { return &md_md5; }

/* The context structs in our headers are laid out identically to the sler_* contexts, so the cast
 * is checked rather than assumed. */
_Static_assert(sizeof(SHA256_CTX) >= sizeof(sler_sha256_ctx), "our SHA-256 state must fit the caller's SHA256_CTX");
_Static_assert(sizeof(SHA_CTX) >= sizeof(sler_sha1_ctx), "our SHA-1 state must fit the caller's SHA_CTX");
_Static_assert(sizeof(MD5_CTX) >= sizeof(sler_md5_ctx), "our MD5 state must fit the caller's MD5_CTX");

int SHA256_Init(SHA256_CTX *c) { sler_sha256_init((sler_sha256_ctx *)c); return 1; }
int SHA256_Update(SHA256_CTX *c, const void *data, size_t len) {
    sler_sha256_update((sler_sha256_ctx *)c, data, len);
    return 1;
}
int SHA256_Final(unsigned char *md, SHA256_CTX *c) {
    sler_sha256_final((sler_sha256_ctx *)c, md);
    return 1;
}
unsigned char *SHA256(const unsigned char *d, size_t n, unsigned char *md) {
    static unsigned char buf[32];
    unsigned char *out = md ? md : buf;
    sler_sha256(d, n, out);
    return out;
}

int SHA1_Init(SHA_CTX *c) { sler_sha1_init((sler_sha1_ctx *)c); return 1; }
int SHA1_Update(SHA_CTX *c, const void *data, size_t len) {
    sler_sha1_update((sler_sha1_ctx *)c, data, len);
    return 1;
}
int SHA1_Final(unsigned char *md, SHA_CTX *c) {
    sler_sha1_final((sler_sha1_ctx *)c, md);
    return 1;
}
unsigned char *SHA1(const unsigned char *d, size_t n, unsigned char *md) {
    static unsigned char buf[20];
    unsigned char *out = md ? md : buf;
    sler_sha1(d, n, out);
    return out;
}
int SHA_Init(SHA_CTX *c) { return SHA1_Init(c); }
int SHA_Update(SHA_CTX *c, const void *data, size_t len) { return SHA1_Update(c, data, len); }
int SHA_Final(unsigned char *md, SHA_CTX *c) { return SHA1_Final(md, c); }

int MD5_Init(MD5_CTX *c) { sler_md5_init((sler_md5_ctx *)c); return 1; }
int MD5_Update(MD5_CTX *c, const void *data, size_t len) {
    sler_md5_update((sler_md5_ctx *)c, data, len);
    return 1;
}
int MD5_Final(unsigned char *md, MD5_CTX *c) {
    sler_md5_final((sler_md5_ctx *)c, md);
    return 1;
}
unsigned char *MD5(const unsigned char *d, size_t n, unsigned char *md) {
    static unsigned char buf[16];
    unsigned char *out = md ? md : buf;
    sler_md5(d, n, out);
    return out;
}

unsigned char *HMAC(const EVP_MD *evp_md, const void *key, int key_len,
                    const unsigned char *d, size_t n, unsigned char *md, unsigned int *md_len) {
    static unsigned char buf[32];
    unsigned char *out = md ? md : buf;
    if (!evp_md) return NULL;
    switch (evp_md->id) {
    case MD_SHA256:
        sler_hmac_sha256(key, (size_t)key_len, d, n, out);
        if (md_len) *md_len = 32;
        break;
    case MD_SHA1:
        sler_hmac_sha1(key, (size_t)key_len, d, n, out);
        if (md_len) *md_len = 20;
        break;
    case MD_MD5:
        sler_hmac_md5(key, (size_t)key_len, d, n, out);
        if (md_len) *md_len = 16;
        break;
    default:
        return NULL;
    }
    return out;
}

struct evp_md_ctx_st {
    const EVP_MD *md;
    sler_sha256_ctx s256;
    sler_sha1_ctx s1;
    sler_md5_ctx m5;
    int active;
};

EVP_MD_CTX *EVP_MD_CTX_new(void) { return calloc(1, sizeof(EVP_MD_CTX)); }
void EVP_MD_CTX_free(EVP_MD_CTX *ctx) { free(ctx); }

int EVP_DigestInit_ex(EVP_MD_CTX *ctx, const EVP_MD *type, ENGINE *impl) {
    (void)impl;
    if (!ctx || !type) return 0;
    ctx->md = type;
    switch (type->id) {
    case MD_SHA256: sler_sha256_init(&ctx->s256); break;
    case MD_SHA1: sler_sha1_init(&ctx->s1); break;
    case MD_MD5: sler_md5_init(&ctx->m5); break;
    default: return 0;
    }
    ctx->active = 1;
    return 1;
}

int EVP_DigestUpdate(EVP_MD_CTX *ctx, const void *data, size_t count) {
    if (!ctx || !ctx->active || !ctx->md) return 0;
    switch (ctx->md->id) {
    case MD_SHA256: sler_sha256_update(&ctx->s256, data, count); break;
    case MD_SHA1: sler_sha1_update(&ctx->s1, data, count); break;
    case MD_MD5: sler_md5_update(&ctx->m5, data, count); break;
    default: return 0;
    }
    return 1;
}

int EVP_DigestFinal_ex(EVP_MD_CTX *ctx, unsigned char *md, unsigned int *size) {
    if (!ctx || !ctx->active || !ctx->md || !md) return 0;
    switch (ctx->md->id) {
    case MD_SHA256: sler_sha256_final(&ctx->s256, md); break;
    case MD_SHA1: sler_sha1_final(&ctx->s1, md); break;
    case MD_MD5: sler_md5_final(&ctx->m5, md); break;
    default: return 0;
    }
    if (size) *size = (unsigned int)ctx->md->size;
    return 1;
}

/* ---------------------------------------------------------------- ciphers */

enum { CIPHER_CBC = 1, CIPHER_ECB, CIPHER_GCM };

struct evp_cipher_st {
    int mode;
    int keybits;
    int ivlen;
};

static const EVP_CIPHER c_aes_128_cbc = { CIPHER_CBC, 128, 16 };
static const EVP_CIPHER c_aes_192_cbc = { CIPHER_CBC, 192, 16 };
static const EVP_CIPHER c_aes_256_cbc = { CIPHER_CBC, 256, 16 };
static const EVP_CIPHER c_aes_128_ecb = { CIPHER_ECB, 128, 0 };
static const EVP_CIPHER c_aes_256_ecb = { CIPHER_ECB, 256, 0 };
static const EVP_CIPHER c_aes_128_gcm = { CIPHER_GCM, 128, 12 };
static const EVP_CIPHER c_aes_192_gcm = { CIPHER_GCM, 192, 12 };
static const EVP_CIPHER c_aes_256_gcm = { CIPHER_GCM, 256, 12 };

const EVP_CIPHER *EVP_aes_128_cbc(void) { return &c_aes_128_cbc; }
const EVP_CIPHER *EVP_aes_192_cbc(void) { return &c_aes_192_cbc; }
const EVP_CIPHER *EVP_aes_256_cbc(void) { return &c_aes_256_cbc; }
const EVP_CIPHER *EVP_aes_128_ecb(void) { return &c_aes_128_ecb; }
const EVP_CIPHER *EVP_aes_256_ecb(void) { return &c_aes_256_ecb; }
const EVP_CIPHER *EVP_aes_128_gcm(void) { return &c_aes_128_gcm; }
const EVP_CIPHER *EVP_aes_192_gcm(void) { return &c_aes_192_gcm; }
const EVP_CIPHER *EVP_aes_256_gcm(void) { return &c_aes_256_gcm; }

struct evp_cipher_ctx_st {
    const EVP_CIPHER *cipher;
    int enc;
    int padding;
    int ivlen;
    unsigned char key[32];
    unsigned char iv[16];
    sler_aes aes;
    int aes_ready;

    /* CBC/ECB: bytes held back from the previous update */
    unsigned char hold[64];
    int hold_len;

    /* GCM: everything is authenticated at Final, so the input is kept until then */
    unsigned char *gcm_in;
    size_t gcm_len, gcm_cap;
    unsigned char *aad;
    size_t aad_len, aad_cap;
    unsigned char tag[16];
    int tag_len;
};

EVP_CIPHER_CTX *EVP_CIPHER_CTX_new(void) { return calloc(1, sizeof(EVP_CIPHER_CTX)); }

void EVP_CIPHER_CTX_free(EVP_CIPHER_CTX *ctx) {
    if (!ctx) return;
    free(ctx->gcm_in);
    free(ctx->aad);
    OPENSSL_cleanse(ctx, sizeof *ctx);
    free(ctx);
}

int EVP_CIPHER_CTX_set_padding(EVP_CIPHER_CTX *ctx, int pad) {
    if (!ctx) return 0;
    ctx->padding = pad ? 1 : 0;
    return 1;
}

int EVP_CIPHER_CTX_iv_length(const EVP_CIPHER_CTX *ctx) {
    return ctx && ctx->cipher ? ctx->ivlen : 0;
}

static int append_buf(unsigned char **buf, size_t *len, size_t *cap, const unsigned char *data, size_t n) {
    if (*len + n > *cap) {
        size_t want = *cap ? *cap : 64;
        while (want < *len + n) want *= 2;
        unsigned char *nb = realloc(*buf, want);
        if (!nb) return -1;
        *buf = nb;
        *cap = want;
    }
    memcpy(*buf + *len, data, n);
    *len += n;
    return 0;
}

int EVP_CIPHER_CTX_ctrl(EVP_CIPHER_CTX *ctx, int type, int arg, void *ptr) {
    if (!ctx) return 0;
    switch (type) {
    case EVP_CTRL_GCM_SET_IVLEN:
        if (arg <= 0 || arg > 16) return 0;
        ctx->ivlen = arg;
        return 1;
    case EVP_CTRL_GCM_GET_TAG:
        if (ctx->tag_len == 0 || !ptr) return 0;
        if (arg != ctx->tag_len) return 0;
        memcpy(ptr, ctx->tag, (size_t)ctx->tag_len);
        return 1;
    case EVP_CTRL_GCM_SET_TAG:
        if (arg <= 0 || arg > 16 || !ptr) return 0;
        memcpy(ctx->tag, ptr, (size_t)arg);
        ctx->tag_len = arg;
        return 1;
    default:
        return 0;
    }
}

static int cipher_init(EVP_CIPHER_CTX *ctx, const EVP_CIPHER *type, const unsigned char *key,
                       const unsigned char *iv) {
    if (type) {
        ctx->cipher = type;
        ctx->ivlen = type->ivlen ? type->ivlen : 12;
    }
    if (!ctx->cipher) return 0;
    if (key) {
        size_t keylen = (size_t)ctx->cipher->keybits / 8;
        memcpy(ctx->key, key, keylen);
        sler_aes_init(&ctx->aes, ctx->key, keylen);
        ctx->aes_ready = 1;
    }
    if (iv) {
        if (ctx->ivlen > 16) return 0;
        memcpy(ctx->iv, iv, (size_t)ctx->ivlen);
    }
    return 1;
}

int EVP_EncryptInit_ex(EVP_CIPHER_CTX *ctx, const EVP_CIPHER *type, ENGINE *impl,
                       const unsigned char *key, const unsigned char *iv) {
    (void)impl;
    if (!ctx) return 0;
    ctx->enc = 1;
    if (type && ctx->cipher != type) {
        ctx->padding = 1;
        ctx->tag_len = 0;
    }
    return cipher_init(ctx, type, key, iv);
}

int EVP_DecryptInit_ex(EVP_CIPHER_CTX *ctx, const EVP_CIPHER *type, ENGINE *impl,
                       const unsigned char *key, const unsigned char *iv) {
    (void)impl;
    if (!ctx) return 0;
    ctx->enc = 0;
    if (type && ctx->cipher != type) {
        ctx->padding = 1;
        ctx->tag_len = 0;
    }
    return cipher_init(ctx, type, key, iv);
}

/* CBC/ECB update: a 64-byte pending window is enough -- every full block is emitted immediately,
 * and only the trailing partial block (plus, on decrypt with padding, the final full block that has
 * to be unpadded at Final) stays behind. Input is consumed in windows so a caller passing a whole
 * message through one Update works the same as a caller passing it a block at a time. */
static int block_update(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl,
                        const unsigned char *in, int inl) {
    if (!ctx->aes_ready) return 0;
    int produced = 0;
    while (inl > 0) {
        int space = (int)sizeof ctx->hold - ctx->hold_len;
        int take = inl < space ? inl : space;
        memcpy(ctx->hold + ctx->hold_len, in, (size_t)take);
        ctx->hold_len += take;
        in += take;
        inl -= take;

        int total = ctx->hold_len;
        int usable;
        if (ctx->enc) usable = (total / 16) * 16;
        else if (ctx->padding) usable = total >= 32 ? ((total - 16) / 16) * 16 : 0;
        else usable = (total / 16) * 16;

        if (usable > 0) {
            unsigned char iv[16];
            memcpy(iv, ctx->iv, 16);
            for (int i = 0; i < usable; i += 16) {
                if (ctx->cipher->mode == CIPHER_CBC) {
                    if (ctx->enc) sler_aes_cbc_encrypt(&ctx->aes, iv, ctx->hold + i, 16, out + produced + i);
                    else sler_aes_cbc_decrypt(&ctx->aes, iv, ctx->hold + i, 16, out + produced + i);
                } else {
                    if (ctx->enc) sler_aes_ecb_encrypt(&ctx->aes, ctx->hold + i, 16, out + produced + i);
                    else sler_aes_ecb_decrypt(&ctx->aes, ctx->hold + i, 16, out + produced + i);
                }
            }
            memcpy(ctx->iv, iv, 16);
            produced += usable;
            ctx->hold_len -= usable;
            memmove(ctx->hold, ctx->hold + usable, (size_t)ctx->hold_len);
        }
    }
    *outl = produced;
    return 1;
}

int EVP_EncryptUpdate(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl,
                      const unsigned char *in, int inl) {
    if (!ctx || !outl) return 0;
    *outl = 0;
    if (!ctx->cipher) return 0;

    if (ctx->cipher->mode == CIPHER_GCM) {
        if (!out) {                                   /* AAD */
            if (inl > 0 && append_buf(&ctx->aad, &ctx->aad_len, &ctx->aad_cap, in, (size_t)inl) != 0) return 0;
            return 1;
        }
        if (inl > 0 && append_buf(&ctx->gcm_in, &ctx->gcm_len, &ctx->gcm_cap, in, (size_t)inl) != 0) return 0;
        return 1;
    }

    return block_update(ctx, out, outl, in, inl);
}

int EVP_DecryptUpdate(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl,
                      const unsigned char *in, int inl) {
    return EVP_EncryptUpdate(ctx, out, outl, in, inl);
}

int EVP_EncryptFinal_ex(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl) {
    if (!ctx || !outl) return 0;
    *outl = 0;
    if (!ctx->cipher) return 0;

    if (ctx->cipher->mode == CIPHER_GCM) {
        if (!ctx->aes_ready) return 0;
        size_t n = ctx->gcm_len;
        unsigned char *ct = malloc(n ? n : 1);
        if (!ct) return 0;
        sler_aes_gcm_encrypt_iv(&ctx->aes, ctx->iv, (size_t)ctx->ivlen, ctx->aad, ctx->aad_len,
                                ctx->gcm_in, n, ct, ctx->tag);
        if (out && n) memcpy(out, ct, n);
        ctx->tag_len = 16;
        free(ct);
        *outl = (int)n;
        return 1;
    }

    if (!ctx->padding) {
        if (ctx->hold_len != 0) return 0;
        return 1;
    }

    /* PKCS#7: pad out to a full block, always adding at least one byte */
    unsigned char block[16];
    int have = ctx->hold_len;
    memcpy(block, ctx->hold, (size_t)have);
    int pad = 16 - have;
    memset(block + have, pad, (size_t)pad);
    unsigned char iv[16];
    memcpy(iv, ctx->iv, 16);
    if (ctx->cipher->mode == CIPHER_CBC) sler_aes_cbc_encrypt(&ctx->aes, iv, block, 16, out);
    else sler_aes_ecb_encrypt(&ctx->aes, block, 16, out);
    memcpy(ctx->iv, iv, 16);
    ctx->hold_len = 0;
    *outl = 16;
    return 1;
}

int EVP_DecryptFinal_ex(EVP_CIPHER_CTX *ctx, unsigned char *out, int *outl) {
    if (!ctx || !outl) return 0;
    *outl = 0;
    if (!ctx->cipher) return 0;

    if (ctx->cipher->mode == CIPHER_GCM) {
        if (!ctx->aes_ready) return 0;
        if (ctx->tag_len != 16) return 0;
        size_t n = ctx->gcm_len;
        unsigned char *pt = malloc(n ? n : 1);
        if (!pt) return 0;
        int rc = sler_aes_gcm_decrypt_iv(&ctx->aes, ctx->iv, (size_t)ctx->ivlen, ctx->aad, ctx->aad_len,
                                         ctx->gcm_in, n, ctx->tag, pt);
        if (rc != 0) {
            free(pt);
            return 0;                 /* forged tag: no plaintext escapes */
        }
        if (out && n) memcpy(out, pt, n);
        free(pt);
        *outl = (int)n;
        return 1;
    }

    if (!ctx->padding) {
        if (ctx->hold_len != 0) return 0;
        return 1;
    }

    if (ctx->hold_len != 16) return 0;      /* a full final block must be pending */
    unsigned char plain[16];
    unsigned char iv[16];
    memcpy(iv, ctx->iv, 16);
    if (ctx->cipher->mode == CIPHER_CBC) sler_aes_cbc_decrypt(&ctx->aes, iv, ctx->hold, 16, plain);
    else sler_aes_ecb_decrypt(&ctx->aes, ctx->hold, 16, plain);

    unsigned char pad = plain[15];
    if (pad == 0 || pad > 16) return 0;
    for (int i = 0; i < pad; i++) {
        if (plain[15 - i] != pad) return 0;
    }
    int n = 16 - pad;
    if (out && n) memcpy(out, plain, (size_t)n);
    ctx->hold_len = 0;
    *outl = n;
    return 1;
}

/* ---------------------------------------------------------------- rand / misc */

int RAND_bytes(unsigned char *buf, int num) {
    if (num < 0) return 0;
    return sler_random_bytes(buf, (size_t)num) == 0 ? 1 : 0;
}

int RAND_status(void) { return 1; }

void *CRYPTO_malloc(size_t num, const char *file, int line) {
    (void)file;
    (void)line;
    return malloc(num);
}

void CRYPTO_free(void *ptr, const char *file, int line) {
    (void)file;
    (void)line;
    free(ptr);
}


/* Not what OpenSSL guarantees: this is a plain volatile byte loop, not a compiler barrier that
 * survives a hostile optimiser. It stops accidental disclosure through reuse, nothing more. */
void OPENSSL_cleanse(void *ptr, size_t len) {
    volatile unsigned char *p = ptr;
    if (!p) return;
    while (len--) *p++ = 0;
}

int CRYPTO_memcmp(const void *a, const void *b, size_t len) {
    const unsigned char *x = a, *y = b;
    unsigned char diff = 0;
    for (size_t i = 0; i < len; i++) diff |= (unsigned char)(x[i] ^ y[i]);
    return diff != 0;
}

int OPENSSL_init_crypto(uint64_t opts, const OPENSSL_INIT_SETTINGS *settings) {
    (void)opts;
    (void)settings;
    return 1;
}
