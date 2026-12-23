/*
 * tools/aa_b64.c -- self-contained base64 encode/decode for slermes.
 *
 * build:
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -Wall -Wextra -o aa_b64.exe tools/aa_b64.c
 *
 * usage:
 *   aa_b64 --encode     < raw.bin  > raw.b64
 *   aa_b64 --decode     < raw.b64  > raw.bin
 *   aa_b64 --selftest
 *
 * Encoding is RFC 4648 section 4 (standard alphabet, '=' padding). Decoding skips ASCII whitespace and rejects
 * non-alphabet bytes, bad padding, truncated groups and non-canonical trailing bits.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static const char b64_alphabet[65] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int b64_value(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

static int b64_is_space(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v';
}

static size_t b64_encode(const unsigned char *src, size_t len, unsigned char *dst) {
    size_t i, out = 0;

    for (i = 0; i < len; i += 3) {
        size_t left = len - i;
        unsigned b0 = src[i];
        unsigned b1 = left > 1 ? src[i + 1] : 0;
        unsigned b2 = left > 2 ? src[i + 2] : 0;

        dst[out++] = (unsigned char)b64_alphabet[b0 >> 2];
        dst[out++] = (unsigned char)b64_alphabet[((b0 & 0x03) << 4) | (b1 >> 4)];
        dst[out++] = left > 1 ? (unsigned char)b64_alphabet[((b1 & 0x0f) << 2) | (b2 >> 6)] : (unsigned char)'=';
        dst[out++] = left > 2 ? (unsigned char)b64_alphabet[b2 & 0x3f] : (unsigned char)'=';
    }
    return out;
}

static int b64_decode(const unsigned char *src, size_t len, unsigned char *dst, size_t *dst_len, const char **why) {
    unsigned acc = 0;
    int nbits = 0;
    size_t out = 0, ndata = 0, npad = 0, i;

    for (i = 0; i < len; i++) {
        unsigned char c = src[i];
        int v;

        if (b64_is_space(c)) continue;
        if (c == '=') {
            if (ndata == 0 || npad >= 2) {
                *why = "misplaced padding";
                return -1;
            }
            npad++;
            continue;
        }
        if (npad != 0) {
            *why = "data after padding";
            return -1;
        }
        v = b64_value(c);
        if (v < 0) {
            *why = "invalid base64 character";
            return -1;
        }
        ndata++;
        acc = (acc << 6) | (unsigned)v;
        nbits += 6;
        if (nbits >= 8) {
            nbits -= 8;
            dst[out++] = (unsigned char)((acc >> nbits) & 0xffu);
        }
    }

    {
        size_t rem = ndata % 4;

        if (rem == 1) {
            *why = "truncated base64 group";
            return -1;
        }
        if (npad != 0 && ((rem == 2 && npad != 2) || (rem == 3 && npad != 1) || rem == 0)) {
            *why = "wrong amount of padding";
            return -1;
        }
    }
    if (nbits > 0 && (acc & ((1u << nbits) - 1u)) != 0) {
        *why = "non-canonical trailing bits";
        return -1;
    }
    *dst_len = out;
    return 0;
}

static unsigned char *read_all(FILE *in, size_t *len_out) {
    size_t cap = 65536, len = 0;
    unsigned char *buf = malloc(cap);

    if (!buf) return NULL;
    for (;;) {
        size_t got;

        if (len == cap) {
            unsigned char *grown;

            if (cap > (size_t)-1 / 2) {
                free(buf);
                return NULL;
            }
            cap *= 2;
            grown = realloc(buf, cap);
            if (!grown) {
                free(buf);
                return NULL;
            }
            buf = grown;
        }
        got = fread(buf + len, 1, cap - len, in);
        len += got;
        if (got == 0) break;
    }
    if (ferror(in)) {
        free(buf);
        return NULL;
    }
    *len_out = len;
    return buf;
}

static void set_binary_io(void) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
}

static int run_encode(void) {
    unsigned char *in, *out;
    size_t len = 0, cap, olen;
    int rc = 0;

    set_binary_io();
    in = read_all(stdin, &len);
    if (!in) {
        fprintf(stderr, "aa_b64: cannot read stdin\n");
        return 2;
    }
    if (len > ((size_t)-1 - 1) / 2) {
        fprintf(stderr, "aa_b64: input too large\n");
        free(in);
        return 2;
    }
    cap = 4 * ((len + 2) / 3) + 1;
    out = malloc(cap);
    if (!out) {
        fprintf(stderr, "aa_b64: out of memory\n");
        free(in);
        return 2;
    }
    olen = b64_encode(in, len, out);
    if (olen != 0 && fwrite(out, 1, olen, stdout) != olen) rc = 2;
    if (fflush(stdout) != 0) rc = 2;
    if (rc != 0) fprintf(stderr, "aa_b64: write failed\n");
    free(out);
    free(in);
    return rc;
}

static int run_decode(void) {
    unsigned char *in, *out;
    size_t len = 0, cap, olen = 0;
    const char *why = "";
    int rc = 0;

    set_binary_io();
    in = read_all(stdin, &len);
    if (!in) {
        fprintf(stderr, "aa_b64: cannot read stdin\n");
        return 2;
    }
    if (len > ((size_t)-1 - 4) / 3) {
        fprintf(stderr, "aa_b64: input too large\n");
        free(in);
        return 2;
    }
    cap = 3 * (len / 4 + 1) + 3;
    out = malloc(cap);
    if (!out) {
        fprintf(stderr, "aa_b64: out of memory\n");
        free(in);
        return 2;
    }
    if (b64_decode(in, len, out, &olen, &why) != 0) {
        fprintf(stderr, "aa_b64: %s\n", why);
        free(out);
        free(in);
        return 2;
    }
    if (olen != 0 && fwrite(out, 1, olen, stdout) != olen) rc = 2;
    if (fflush(stdout) != 0) rc = 2;
    if (rc != 0) fprintf(stderr, "aa_b64: write failed\n");
    free(out);
    free(in);
    return rc;
}

static int selftest_case(const void *src, size_t len, const char *expect) {
    size_t ecap = 4 * ((len + 2) / 3) + 1;
    char *enc = malloc(ecap);
    unsigned char *dec;
    size_t elen, dlen = 0;
    const char *why = "";
    int ok = 1;

    if (!enc) return 0;
    elen = b64_encode((const unsigned char *)src, len, (unsigned char *)enc);
    enc[elen] = '\0';

    if (expect && (elen != strlen(expect) || memcmp(enc, expect, elen) != 0)) {
        fprintf(stderr, "selftest: encode mismatch for %zu bytes: got \"%s\"\n", len, enc);
        ok = 0;
    }
    dec = malloc(3 * (elen / 4 + 1) + 3);
    if (!dec) {
        free(enc);
        return 0;
    }
    if (ok && b64_decode((const unsigned char *)enc, elen, dec, &dlen, &why) != 0) {
        fprintf(stderr, "selftest: decode failed (%s) for \"%s\"\n", why, enc);
        ok = 0;
    }
    if (ok && (dlen != len || (len != 0 && memcmp(dec, src, len) != 0))) {
        fprintf(stderr, "selftest: round-trip mismatch for \"%s\"\n", enc);
        ok = 0;
    }
    free(dec);
    free(enc);
    return ok;
}

static int selftest(void) {
    static const struct {
        const char *text;
        const char *b64;
    } known[] = {
        { "", "" },
        { "f", "Zg==" },
        { "fo", "Zm8=" },
        { "foo", "Zm9v" },
        { "foob", "Zm9vYg==" },
        { "fooba", "Zm9vYmE=" },
        { "foobar", "Zm9vYmFy" },
        { "Hello, World!", "SGVsbG8sIFdvcmxkIQ==" },
        { "slermes", "c2xlcm1lcw==" },
        { "base64 of a longer sentence round-trips", NULL },
    };
    unsigned char all[256];
    unsigned char spaced[] = " Zm9v\r\nYmFy\t";
    unsigned char bad[] = "Zm9v!";
    unsigned char out[64];
    size_t dlen = 0, i;
    const char *why = "";
    int ok = 1;

    for (i = 0; i < sizeof(known) / sizeof(known[0]); i++)
        if (!selftest_case(known[i].text, strlen(known[i].text), known[i].b64)) ok = 0;
    for (i = 0; i < sizeof(all); i++) all[i] = (unsigned char)i;
    if (!selftest_case(all, sizeof(all), NULL)) ok = 0;

    if (b64_decode(spaced, sizeof(spaced) - 1, out, &dlen, &why) != 0 || dlen != 6 || memcmp(out, "foobar", 6) != 0) {
        fprintf(stderr, "selftest: whitespace-tolerant decode failed\n");
        ok = 0;
    }
    if (b64_decode(bad, sizeof(bad) - 1, out, &dlen, &why) == 0) {
        fprintf(stderr, "selftest: invalid input was accepted\n");
        ok = 0;
    }
    if (!ok) {
        fprintf(stderr, "selftest: FAILED\n");
        return 1;
    }
    puts("OK");
    return 0;
}

static void usage(FILE *to) {
    fputs("usage: aa_b64 --encode | --decode | --selftest\n", to);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        usage(stderr);
        return 1;
    }
    if (strcmp(argv[1], "--encode") == 0 || strcmp(argv[1], "-e") == 0) return run_encode();
    if (strcmp(argv[1], "--decode") == 0 || strcmp(argv[1], "-d") == 0) return run_decode();
    if (strcmp(argv[1], "--selftest") == 0) return selftest();
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        usage(stdout);
        return 0;
    }
    fprintf(stderr, "aa_b64: unknown argument '%s'\n", argv[1]);
    usage(stderr);
    return 1;
}
