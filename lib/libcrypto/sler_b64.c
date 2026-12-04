/* Base64 and PEM, in C11.
 *
 * The tree reaches OpenSSL for this through the BIO layer (BIO_f_base64, BIO_new_mem_buf,
 * PEM_read_bio_PrivateKey). These are the same primitives without the abstraction: RFC 4648 base64,
 * and a PEM block extractor that finds a labelled block, joins its lines and decodes the body.
 *
 * The decoder is strict: it rejects characters outside the alphabet and refuses lengths that cannot
 * come from real base64, because a decoder that silently skips junk turns a corrupt key into a
 * different key.
 */

#include "sler_b64.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

size_t sler_b64_encode(const uint8_t *in, size_t len, char *out) {
    size_t o = 0;
    size_t i = 0;
    for (; i + 3 <= len; i += 3) {
        uint32_t v = ((uint32_t)in[i] << 16) | ((uint32_t)in[i + 1] << 8) | in[i + 2];
        out[o++] = B64[(v >> 18) & 63];
        out[o++] = B64[(v >> 12) & 63];
        out[o++] = B64[(v >> 6) & 63];
        out[o++] = B64[v & 63];
    }
    if (i + 1 == len) {
        uint32_t v = (uint32_t)in[i] << 16;
        out[o++] = B64[(v >> 18) & 63];
        out[o++] = B64[(v >> 12) & 63];
        out[o++] = '=';
        out[o++] = '=';
    } else if (i + 2 == len) {
        uint32_t v = ((uint32_t)in[i] << 16) | ((uint32_t)in[i + 1] << 8);
        out[o++] = B64[(v >> 18) & 63];
        out[o++] = B64[(v >> 12) & 63];
        out[o++] = B64[(v >> 6) & 63];
        out[o++] = '=';
    }
    out[o] = 0;
    return o;
}

size_t sler_b64_encoded_len(size_t len) { return ((len + 2) / 3) * 4; }

static int b64_val(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

int sler_b64_decode(const char *in, size_t len, uint8_t *out, size_t *out_len) {
    if (!in || !out || !out_len) return -1;
    if (len % 4 != 0) return -1;

    size_t o = 0;
    for (size_t i = 0; i < len; i += 4) {
        int pad = 0;
        int v[4];
        for (int j = 0; j < 4; j++) {
            char c = in[i + j];
            if (c == '=') {
                /* padding only allowed in the last group, and only in the last two positions */
                if (i + 4 != len || j < 2) return -1;
                pad++;
                v[j] = 0;
            } else {
                v[j] = b64_val(c);
                if (v[j] < 0) return -1;
                if (pad) return -1;   /* data after padding */
            }
        }
        uint32_t w = ((uint32_t)v[0] << 18) | ((uint32_t)v[1] << 12) | ((uint32_t)v[2] << 6) | (uint32_t)v[3];
        out[o++] = (uint8_t)(w >> 16);
        if (pad < 2) out[o++] = (uint8_t)(w >> 8);
        if (pad < 1) out[o++] = (uint8_t)w;
    }
    *out_len = o;
    return 0;
}

/* Find `-----BEGIN <label>-----` ... `-----END <label>-----`, skip line breaks in the body, decode.
 * The caller owns the returned buffer. */
int sler_pem_extract(const char *pem, const char *label, uint8_t **der, size_t *der_len) {
    if (!pem || !label || !der || !der_len) return -1;

    char begin[128], end[128];
    snprintf(begin, sizeof begin, "-----BEGIN %s-----", label);
    snprintf(end, sizeof end, "-----END %s-----", label);

    const char *b = strstr(pem, begin);
    if (!b) return -1;
    b += strlen(begin);
    const char *e = strstr(b, end);
    if (!e) return -1;

    size_t body_len = (size_t)(e - b);
    char *body = malloc(body_len + 1);
    if (!body) return -1;
    size_t n = 0;
    for (const char *p = b; p < e; p++) {
        if (*p == '\r' || *p == '\n' || *p == ' ' || *p == '\t') continue;
        body[n++] = *p;
    }
    body[n] = 0;
    if (n % 4 != 0) {
        free(body);
        return -1;
    }

    size_t cap = n / 4 * 3 + 3;
    uint8_t *out = malloc(cap);
    if (!out) {
        free(body);
        return -1;
    }
    size_t produced = 0;
    int rc = sler_b64_decode(body, n, out, &produced);
    free(body);
    if (rc != 0) {
        free(out);
        return -1;
    }
    *der = out;
    *der_len = produced;
    return 0;
}
