/* aa_sha256.c -- self-contained SHA-256 (FIPS 180-4) in C11.
 *
 * Usage:
 *   aa_sha256 --selftest        run the standard empty and "abc" vectors; print OK
 *   aa_sha256 --hex <text>      print the SHA-256 of <text> in lowercase hex
 *   aa_sha256 --hex             read stdin to EOF and print its SHA-256
 *   aa_sha256 --hex -           same as above, explicitly
 *
 * No external libraries, no allocation, no platform-specific types beyond
 * <stdint.h>. Build:
 *   gcc -std=c11 -O2 -Wall -Wextra -Werror tools/aa_sha256.c -o aa_sha256.exe
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

#define SHA256_BLOCK 64
#define SHA256_DIGEST 32

typedef struct {
    uint32_t h[8];
    uint64_t total;                 /* message bytes absorbed so far */
    unsigned char buf[SHA256_BLOCK];
    size_t buflen;
} sha256_ctx;

static const uint32_t SHA256_K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u,
    0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu,
    0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u,
    0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u,
    0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u,
    0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u
};

static uint32_t rotr32(uint32_t x, unsigned n)
{
    return (x >> n) | (x << (32u - n));
}

static void sha256_init(sha256_ctx *ctx)
{
    ctx->h[0] = 0x6a09e667u;
    ctx->h[1] = 0xbb67ae85u;
    ctx->h[2] = 0x3c6ef372u;
    ctx->h[3] = 0xa54ff53au;
    ctx->h[4] = 0x510e527fu;
    ctx->h[5] = 0x9b05688cu;
    ctx->h[6] = 0x1f83d9abu;
    ctx->h[7] = 0x5be0cd19u;
    ctx->total = 0;
    ctx->buflen = 0;
}

static void sha256_block(sha256_ctx *ctx, const unsigned char *p)
{
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    size_t i;

    for (i = 0; i < 16; i++) {
        w[i] = ((uint32_t)p[i * 4] << 24) |
               ((uint32_t)p[i * 4 + 1] << 16) |
               ((uint32_t)p[i * 4 + 2] << 8) |
               (uint32_t)p[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    a = ctx->h[0];
    b = ctx->h[1];
    c = ctx->h[2];
    d = ctx->h[3];
    e = ctx->h[4];
    f = ctx->h[5];
    g = ctx->h[6];
    h = ctx->h[7];

    for (i = 0; i < 64; i++) {
        uint32_t s1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + s1 + ch + SHA256_K[i] + w[i];
        uint32_t s0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = s0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    ctx->h[0] += a;
    ctx->h[1] += b;
    ctx->h[2] += c;
    ctx->h[3] += d;
    ctx->h[4] += e;
    ctx->h[5] += f;
    ctx->h[6] += g;
    ctx->h[7] += h;
}

static void sha256_update(sha256_ctx *ctx, const void *data, size_t len)
{
    const unsigned char *p = (const unsigned char *)data;

    ctx->total += (uint64_t)len;

    if (ctx->buflen != 0) {
        size_t need = SHA256_BLOCK - ctx->buflen;
        size_t take = len < need ? len : need;
        memcpy(ctx->buf + ctx->buflen, p, take);
        ctx->buflen += take;
        p += take;
        len -= take;
        if (ctx->buflen == SHA256_BLOCK) {
            sha256_block(ctx, ctx->buf);
            ctx->buflen = 0;
        }
    }
    while (len >= SHA256_BLOCK) {
        sha256_block(ctx, p);
        p += SHA256_BLOCK;
        len -= SHA256_BLOCK;
    }
    if (len != 0) {
        memcpy(ctx->buf, p, len);
        ctx->buflen = len;
    }
}

static void sha256_final(sha256_ctx *ctx, unsigned char out[SHA256_DIGEST])
{
    uint64_t bits = ctx->total * 8u;
    unsigned char pad[72];
    size_t padlen = ctx->buflen < 56 ? 56 - ctx->buflen : 120 - ctx->buflen;
    size_t i;

    pad[0] = 0x80;
    memset(pad + 1, 0, padlen - 1);
    for (i = 0; i < 8; i++)
        pad[padlen + i] = (unsigned char)(bits >> (56u - 8u * (unsigned)i));
    sha256_update(ctx, pad, padlen + 8);

    for (i = 0; i < 8; i++) {
        out[i * 4] = (unsigned char)(ctx->h[i] >> 24);
        out[i * 4 + 1] = (unsigned char)(ctx->h[i] >> 16);
        out[i * 4 + 2] = (unsigned char)(ctx->h[i] >> 8);
        out[i * 4 + 3] = (unsigned char)ctx->h[i];
    }
}

static void sha256_hash(const void *data, size_t len, unsigned char out[SHA256_DIGEST])
{
    sha256_ctx ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, data, len);
    sha256_final(&ctx, out);
}

static void digest_to_hex(const unsigned char digest[SHA256_DIGEST], char hex[65])
{
    static const char digits[] = "0123456789abcdef";
    size_t i;

    for (i = 0; i < SHA256_DIGEST; i++) {
        hex[i * 2] = digits[digest[i] >> 4];
        hex[i * 2 + 1] = digits[digest[i] & 0x0fu];
    }
    hex[64] = '\0';
}

static int check_vector(const char *name, const unsigned char *msg, size_t len, const char *want)
{
    unsigned char digest[SHA256_DIGEST];
    char got[65];

    sha256_hash(msg, len, digest);
    digest_to_hex(digest, got);
    if (strcmp(got, want) != 0) {
        fprintf(stderr, "FAIL %s\n  want %s\n  got  %s\n", name, want, got);
        return 1;
    }
    return 0;
}

static int selftest(void)
{
    static const unsigned char abc[] = {'a', 'b', 'c'};
    static const char million_a_want[] =
        "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0";
    unsigned char digest[SHA256_DIGEST];
    unsigned char chunked[SHA256_DIGEST];
    char got[65];
    sha256_ctx ctx;
    size_t i;
    int bad = 0;

    bad |= check_vector("empty", (const unsigned char *)"", 0,
                        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    bad |= check_vector("abc", abc, sizeof abc,
                        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    /* The same "abc" fed one byte at a time must take the buffered path. */
    sha256_init(&ctx);
    for (i = 0; i < sizeof abc; i++)
        sha256_update(&ctx, abc + i, 1);
    sha256_final(&ctx, chunked);
    digest_to_hex(chunked, got);
    if (strcmp(got, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") != 0) {
        fprintf(stderr, "FAIL abc-chunked\n  got  %s\n", got);
        bad = 1;
    }

    /* One million 'a' exercises multi-block chaining and the length field. */
    sha256_init(&ctx);
    for (i = 0; i < 1000000u; i++)
        sha256_update(&ctx, "a", 1);
    sha256_final(&ctx, digest);
    digest_to_hex(digest, got);
    if (strcmp(got, million_a_want) != 0) {
        fprintf(stderr, "FAIL million-a\n  want %s\n  got  %s\n", million_a_want, got);
        bad = 1;
    }

    if (bad)
        return 1;
    puts("OK");
    return 0;
}

static int hex_stdin(void)
{
    sha256_ctx ctx;
    unsigned char buf[4096];
    unsigned char digest[SHA256_DIGEST];
    char hex[65];
    size_t n;

    sha256_init(&ctx);
#if defined(_WIN32)
    _setmode(_fileno(stdin), _O_BINARY);   /* no CRLF translation over a pipe */
#endif
    while ((n = fread(buf, 1, sizeof buf, stdin)) != 0)
        sha256_update(&ctx, buf, n);
    if (ferror(stdin)) {
        fputs("aa_sha256: read error\n", stderr);
        return 1;
    }
    sha256_final(&ctx, digest);
    digest_to_hex(digest, hex);
    puts(hex);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--selftest") == 0)
        return selftest();

    if (argc == 2 && strcmp(argv[1], "--hex") == 0)
        return hex_stdin();

    if (argc == 3 && strcmp(argv[1], "--hex") == 0) {
        unsigned char digest[SHA256_DIGEST];
        char hex[65];

        if (strcmp(argv[2], "-") == 0)
            return hex_stdin();
        sha256_hash(argv[2], strlen(argv[2]), digest);
        digest_to_hex(digest, hex);
        puts(hex);
        return 0;
    }

    fputs("usage: aa_sha256 --selftest\n"
          "       aa_sha256 --hex <text>\n"
          "       aa_sha256 --hex      (read stdin)\n", stderr);
    return 2;
}
