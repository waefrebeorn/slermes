#ifndef SLER_HASH_H
#define SLER_HASH_H

/* Digests and HMACs implemented in C11, so the crypto layer does not have to borrow them.
 *
 * Streaming state is public because callers in this tree hash incrementally (HTTP bodies, websocket
 * frames); the one-shot wrappers exist for the common case.
 */

#include <stddef.h>
#include <stdint.h>

/* No separate "buffered bytes" field: it is len % 64, which keeps the state small enough to live
 * inside the caller's OpenSSL SHA256_CTX when this is used as a drop-in (asserted in the shim). */
typedef struct {
    uint32_t h[8];
    uint64_t len;
    uint8_t buf[64];
} sler_sha256_ctx;

typedef struct {
    uint32_t h[5];
    uint64_t len;
    uint8_t buf[64];
} sler_sha1_ctx;

typedef struct {
    uint32_t h[4];
    uint64_t len;
    uint8_t buf[64];
} sler_md5_ctx;

void sler_sha256_init(sler_sha256_ctx *st);
void sler_sha256_update(sler_sha256_ctx *st, const void *data, size_t len);
void sler_sha256_final(sler_sha256_ctx *st, uint8_t out[32]);
void sler_sha256(const void *data, size_t len, uint8_t out[32]);

void sler_sha1_init(sler_sha1_ctx *st);
void sler_sha1_update(sler_sha1_ctx *st, const void *data, size_t len);
void sler_sha1_final(sler_sha1_ctx *st, uint8_t out[20]);
void sler_sha1(const void *data, size_t len, uint8_t out[20]);

/* SHA-512 and SHA-384 share the compression function and differ in their initial values and how
 * many bytes of the state are emitted. */
typedef struct {
    uint64_t h[8];
    uint64_t len;         /* bytes consumed; buffered bytes are len % 128 */
    uint8_t buf[128];
} sler_sha512_ctx;

void sler_sha512_init(sler_sha512_ctx *st);
void sler_sha384_init(sler_sha512_ctx *st);
void sler_sha512_update(sler_sha512_ctx *st, const void *data, size_t len);
void sler_sha512_final(sler_sha512_ctx *st, uint8_t out[64]);
void sler_sha384_final(sler_sha512_ctx *st, uint8_t out[48]);
void sler_sha512(const void *data, size_t len, uint8_t out[64]);
void sler_sha384(const void *data, size_t len, uint8_t out[48]);

void sler_md5_init(sler_md5_ctx *st);
void sler_md5_update(sler_md5_ctx *st, const void *data, size_t len);
void sler_md5_final(sler_md5_ctx *st, uint8_t out[16]);
void sler_md5(const void *data, size_t len, uint8_t out[16]);

void sler_hmac_sha256(const void *key, size_t key_len, const void *data, size_t data_len, uint8_t out[32]);
void sler_hmac_sha384(const void *key, size_t key_len, const void *data, size_t data_len,
                      uint8_t out[48]);
void sler_hmac_sha1(const void *key, size_t key_len, const void *data, size_t data_len, uint8_t out[20]);
void sler_hmac_md5(const void *key, size_t key_len, const void *data, size_t data_len, uint8_t out[16]);

#endif
