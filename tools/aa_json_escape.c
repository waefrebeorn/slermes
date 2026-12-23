/*
 * tools/aa_json_escape.c -- self-contained JSON string escape/unescape for slermes.
 *
 * build:
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -Wall -Wextra -o aa_json_escape.exe tools/aa_json_escape.c
 *
 * usage:
 *   aa_json_escape --escape     < raw.bin > escaped.txt
 *   aa_json_escape --unescape   < escaped.txt > raw.bin
 *   aa_json_escape --selftest
 *
 * Escaping follows RFC 8259: '"' and '\' are backslash-escaped, the short forms
 * \b \f \n \r \t are used for those controls, every other code unit below 0x20 is
 * written as \u00XX. Bytes >= 0x20 are copied through unchanged (the caller owns
 * charset/UTF-8 validity).
 *
 * Unescaping accepts \" \\ \/ \b \f \n \r \t and \uXXXX, combining surrogate
 * pairs into UTF-8 and rejecting lone surrogates, truncated escapes and any other
 * escape letter.
 */

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

#define JSON_OUT_TOO_SMALL (-1)
#define JSON_BAD_ESCAPE    (-2)

static const char hex_digits[17] = "0123456789abcdef";

static int json_hex_value(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* Encode one code point (BMP or astral) as UTF-8 into dst; returns bytes written. */
static size_t utf8_encode(unsigned long cp, char *dst) {
    if (cp < 0x80) {
        dst[0] = (char)cp;
        return 1;
    }
    if (cp < 0x800) {
        dst[0] = (char)(0xC0 | (cp >> 6));
        dst[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        dst[0] = (char)(0xE0 | (cp >> 12));
        dst[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        dst[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    dst[0] = (char)(0xF0 | (cp >> 18));
    dst[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    dst[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    dst[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

/*
 * Escape src (NUL-terminated, not including the terminating NUL) into dst.
 * Returns the number of bytes written excluding the terminating NUL, or
 * JSON_OUT_TOO_SMALL if dst cannot hold the result plus its terminator.
 * dst and src must not overlap.
 */
static int json_escape(const char *src, char *dst, size_t dstcap) {
    size_t out = 0;
    const unsigned char *p = (const unsigned char *)src;

    for (; *p != (unsigned char)'\0'; p++) {
        char piece[7];
        size_t plen;

        switch (*p) {
        case '"':  plen = 2; piece[0] = '\\'; piece[1] = '"'; break;
        case '\\': plen = 2; piece[0] = '\\'; piece[1] = '\\'; break;
        case '\b': plen = 2; piece[0] = '\\'; piece[1] = 'b'; break;
        case '\f': plen = 2; piece[0] = '\\'; piece[1] = 'f'; break;
        case '\n': plen = 2; piece[0] = '\\'; piece[1] = 'n'; break;
        case '\r': plen = 2; piece[0] = '\\'; piece[1] = 'r'; break;
        case '\t': plen = 2; piece[0] = '\\'; piece[1] = 't'; break;
        default:
            if (*p < 0x20) {
                plen = 6;
                piece[0] = '\\';
                piece[1] = 'u';
                piece[2] = '0';
                piece[3] = '0';
                piece[4] = hex_digits[(*p >> 4) & 0x0F];
                piece[5] = hex_digits[*p & 0x0F];
            } else {
                plen = 1;
                piece[0] = (char)*p;
            }
            break;
        }

        if (out + plen + 1 > dstcap) return JSON_OUT_TOO_SMALL;
        memcpy(dst + out, piece, plen);
        out += plen;
    }

    if (out + 1 > dstcap) return JSON_OUT_TOO_SMALL;
    dst[out] = '\0';
    return (int)out;
}

/* Read exactly four hex digits at src[0..3]; returns code unit or -1. */
static long json_read_u4(const char *src) {
    long value = 0;
    int i;
    for (i = 0; i < 4; i++) {
        int d = json_hex_value((unsigned char)src[i]);
        if (d < 0) return -1;
        value = (value << 4) | d;
    }
    return value;
}

/*
 * Unescape src (NUL-terminated) into dst. Returns bytes written excluding the
 * terminating NUL, JSON_OUT_TOO_SMALL, or JSON_BAD_ESCAPE. dst and src must not
 * overlap.
 */
static int json_unescape(const char *src, char *dst, size_t dstcap) {
    size_t out = 0;
    size_t i = 0;

    while (src[i] != '\0') {
        char piece[4];
        size_t plen;
        unsigned char c = (unsigned char)src[i];

        if (c != '\\') {
            plen = 1;
            piece[0] = (char)c;
            i += 1;
        } else {
            unsigned char e = (unsigned char)src[i + 1];
            if (e == '\0') return JSON_BAD_ESCAPE;
            i += 2;
            switch (e) {
            case '"':  plen = 1; piece[0] = '"';  break;
            case '\\': plen = 1; piece[0] = '\\'; break;
            case '/':  plen = 1; piece[0] = '/';  break;
            case 'b':  plen = 1; piece[0] = '\b'; break;
            case 'f':  plen = 1; piece[0] = '\f'; break;
            case 'n':  plen = 1; piece[0] = '\n'; break;
            case 'r':  plen = 1; piece[0] = '\r'; break;
            case 't':  plen = 1; piece[0] = '\t'; break;
            case 'u': {
                long cp = json_read_u4(src + i);
                if (cp < 0) return JSON_BAD_ESCAPE;
                i += 4;
                if (cp >= 0xD800 && cp <= 0xDBFF) {
                    long lo;
                    if (src[i] != '\\' || src[i + 1] != 'u') return JSON_BAD_ESCAPE;
                    lo = json_read_u4(src + i + 2);
                    if (lo < 0xDC00 || lo > 0xDFFF) return JSON_BAD_ESCAPE;
                    i += 6;
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                    return JSON_BAD_ESCAPE;
                }
                plen = utf8_encode((unsigned long)cp, piece);
                break;
            }
            default:
                return JSON_BAD_ESCAPE;
            }
        }

        if (out + plen + 1 > dstcap) return JSON_OUT_TOO_SMALL;
        memcpy(dst + out, piece, plen);
        out += plen;
    }

    if (out + 1 > dstcap) return JSON_OUT_TOO_SMALL;
    dst[out] = '\0';
    return (int)out;
}

static int check_str(const char *label, const char *got, const char *want) {
    if (strcmp(got, want) == 0) return 1;
    fprintf(stderr, "selftest: %s: got \"%s\" want \"%s\"\n", label, got, want);
    return 0;
}

static int check_int(const char *label, int got, int want) {
    if (got == want) return 1;
    fprintf(stderr, "selftest: %s: got %d want %d\n", label, got, want);
    return 0;
}

static int run_escape(void) {
    size_t cap = 256;
    char *in = (char *)malloc(cap);
    size_t len = 0;
    int got;
    char *out;

    if (in == NULL) return 1;
    for (;;) {
        size_t n = fread(in + len, 1, cap - len, stdin);
        len += n;
        if (n == 0) break;
        if (len == cap) {
            char *grown;
            cap *= 2;
            grown = (char *)realloc(in, cap);
            if (grown == NULL) {
                free(in);
                return 1;
            }
            in = grown;
        }
    }
    in[len] = '\0';

    if (len > (size_t)(INT_MAX / 6)) {
        fprintf(stderr, "aa_json_escape: input too large to escape\n");
        free(in);
        return 1;
    }
    out = (char *)malloc(len * 6 + 1);
    if (out == NULL) {
        free(in);
        return 1;
    }
    got = json_escape(in, out, len * 6 + 1);
    if (got < 0) {
        free(out);
        free(in);
        return 1;
    }
    fwrite(out, 1, (size_t)got, stdout);
    free(out);
    free(in);
    return 0;
}

static int run_unescape(void) {
    size_t cap = 4096;
    char *in = (char *)malloc(cap);
    size_t len = 0;
    int got;
    char *out;

    if (in == NULL) return 1;
    for (;;) {
        size_t n = fread(in + len, 1, cap - len, stdin);
        len += n;
        if (n == 0) break;
        if (len == cap) {
            char *grown;
            cap *= 2;
            grown = (char *)realloc(in, cap);
            if (grown == NULL) {
                free(in);
                return 1;
            }
            in = grown;
        }
    }
    in[len] = '\0';

    out = (char *)malloc(len + 1);
    if (out == NULL) {
        free(in);
        return 1;
    }
    got = json_unescape(in, out, len + 1);
    if (got < 0) {
        fprintf(stderr, "aa_json_escape: invalid escape sequence\n");
        free(out);
        free(in);
        return 1;
    }
    fwrite(out, 1, (size_t)got, stdout);
    free(out);
    free(in);
    return 0;
}

static int selftest(void) {
    char buf[256];
    int ok = 1;

    /* quotes */
    ok &= check_int("escape quote len", json_escape("say \"hi\"", buf, sizeof buf), 10);
    ok &= check_str("escape quote", buf, "say \\\"hi\\\"");

    /* backslashes */
    ok &= check_int("escape backslash len", json_escape("a\\b\\\\c", buf, sizeof buf), 9);
    ok &= check_str("escape backslash", buf, "a\\\\b\\\\\\\\c");

    /* control characters: short forms and generic \u00XX */
    ok &= check_int("escape controls len", json_escape("\b\f\n\r\t\x01\x1f", buf, sizeof buf), 22);
    ok &= check_str("escape controls", buf, "\\b\\f\\n\\r\\t\\u0001\\u001f");

    /* unescape the short forms and the generic form */
    ok &= check_str("unescape short", (json_unescape("\\\"\\\\\\/\\b\\f\\n\\r\\t", buf, sizeof buf) >= 0) ? buf : "<err>",
                    "\"\\/\b\f\n\r\t");
    ok &= check_str("unescape u00", (json_unescape("\\u0001\\u001f", buf, sizeof buf) >= 0) ? buf : "<err>",
                    "\x01\x1f");

    /* unescape surrogate pair -> UTF-8 for U+1F600 */
    ok &= check_str("unescape surrogate", (json_unescape("\\ud83d\\ude00", buf, sizeof buf) >= 0) ? buf : "<err>",
                    "\xf0\x9f\x98\x80");

    /* rejects: lone surrogate, bad hex, unknown escape, truncated */
    ok &= check_int("reject lone hi", json_unescape("\\ud83d", buf, sizeof buf), JSON_BAD_ESCAPE);
    ok &= check_int("reject bad hex", json_unescape("\\u12g4", buf, sizeof buf), JSON_BAD_ESCAPE);
    ok &= check_int("reject unknown", json_unescape("\\x", buf, sizeof buf), JSON_BAD_ESCAPE);
    ok &= check_int("reject truncated", json_unescape("abc\\", buf, sizeof buf), JSON_BAD_ESCAPE);

    /* buffer bound is reported, not overrun */
    ok &= check_int("escape too small", json_escape("\"\"", buf, 3), JSON_OUT_TOO_SMALL);

    /* round-trip: escape then unescape recovers the original bytes */
    {
        const char *original = "quote:\" back:\\ ctrl:\x02\x1f tab:\t end";
        char escaped[256];
        char restored[256];
        int elen = json_escape(original, escaped, sizeof escaped);
        int rlen = (elen >= 0) ? json_unescape(escaped, restored, sizeof restored) : -1;
        ok &= check_int("roundtrip escape ok", elen >= 0, 1);
        ok &= check_int("roundtrip len", rlen, (int)strlen(original));
        ok &= check_str("roundtrip bytes", (rlen >= 0) ? restored : "<err>", original);
    }

    if (!ok) {
        fprintf(stderr, "selftest: FAILED\n");
        return 1;
    }
    puts("OK");
    return 0;
}

static void usage(FILE *to) {
    fputs("usage: aa_json_escape --escape | --unescape | --selftest\n", to);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        usage(stderr);
        return 1;
    }
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    if (strcmp(argv[1], "--escape") == 0 || strcmp(argv[1], "-e") == 0) return run_escape();
    if (strcmp(argv[1], "--unescape") == 0 || strcmp(argv[1], "-u") == 0) return run_unescape();
    if (strcmp(argv[1], "--selftest") == 0) return selftest();
    if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        usage(stdout);
        return 0;
    }
    fprintf(stderr, "aa_json_escape: unknown argument '%s'\n", argv[1]);
    usage(stderr);
    return 1;
}
