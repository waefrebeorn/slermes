#include "sler_der.h"

#include <stdio.h>
#include <string.h>

#include <string.h>

int der_read_tlv(der *d, uint8_t *tag, const uint8_t **body, size_t *body_len) {
    if (!d || d->len < 2) return -1;
    size_t i = 0;
    uint8_t t = d->p[i++];
    size_t len = 0;
    if (d->p[i] & 0x80) {
        int n = d->p[i] & 0x7f;
        /* indefinite length (0x80) is not DER, and a length above 4 bytes is beyond any integer we
         * read; both are rejected rather than guessed at */
        if (n == 0 || n > 4 || d->len < (size_t)(2 + n)) return -1;
        i++;
        for (int j = 0; j < n; j++) len = (len << 8) | d->p[i++];
    } else {
        len = d->p[i++];
    }
    if (d->len < i + len) return -1;
    *tag = t;
    *body = d->p + i;
    *body_len = len;
    d->p += i + len;
    d->len -= i + len;
    return 0;
}

int der_expect(der *d, uint8_t want, const uint8_t **body, size_t *body_len) {
    uint8_t tag;
    if (der_read_tlv(d, &tag, body, body_len) != 0) return -1;
    return tag == want ? 0 : -1;
}

int der_peek_tag(const der *d, uint8_t *tag) {
    if (!d || d->len < 1) return -1;
    *tag = d->p[0];
    return 0;
}

/* DER encodes an OID as 7-bit groups with the first arc pair folded into one byte. Comparing against
 * a dotted string means re-deriving that first byte rather than storing OID tables. */
int der_oid_equals(const uint8_t *oid, size_t oid_len, const char *dotted) {
    if (!oid || !dotted || oid_len == 0) return 0;

    unsigned long arcs[32];
    int n_arcs = 0;
    const char *s = dotted;
    while (*s && n_arcs < 32) {
        unsigned long v = 0;
        if (*s < '0' || *s > '9') return 0;
        while (*s >= '0' && *s <= '9') {
            v = v * 10 + (unsigned long)(*s - '0');
            s++;
        }
        arcs[n_arcs++] = v;
        if (*s == '.') s++;
        else if (*s) return 0;
    }
    if (n_arcs < 2) return 0;

    size_t i = 0;
    /* first byte: 40*arc0 + arc1 */
    unsigned long first = 40 * arcs[0] + arcs[1];
    if (i >= oid_len || oid[i] != (uint8_t)first) return 0;
    i++;

    for (int a = 2; a < n_arcs; a++) {
        unsigned long v = 0;
        int shifts = 0;
        for (;;) {
            if (i >= oid_len || shifts > 5) return 0;
            uint8_t b = oid[i++];
            v = (v << 7) | (unsigned long)(b & 0x7f);
            shifts++;
            if (!(b & 0x80)) break;
        }
        if (v != arcs[a]) return 0;
    }
    return i == oid_len;
}

/* Renders an OID body as a dotted string. Only the arcs that fit in 32 bits are decoded, which is
 * every arc X.509 uses in practice; anything larger makes the whole call fail rather than wrap. */
int der_oid_to_string(const uint8_t *oid, size_t oid_len, char *out, size_t cap) {
    if (!oid || oid_len == 0 || !out || cap == 0) return -1;

    size_t used = 0;
    int first = 1;
    size_t i = 0;
    while (i < oid_len) {
        uint64_t arc = 0;
        int bits = 0;
        uint8_t b;
        do {
            if (i >= oid_len) return -1;
            b = oid[i++];
            if (bits > 56) return -1;          /* an arc beyond 64 bits is not a real OID here */
            arc = (arc << 7) | (b & 0x7f);
            bits += 7;
        } while (b & 0x80);

        if (first) {
            uint64_t a0 = arc < 40 ? 0 : (arc < 80 ? 1 : 2);
            uint64_t a1 = arc - a0 * 40;
            int n = snprintf(out + used, cap - used, "%llu.%llu",
                             (unsigned long long)a0, (unsigned long long)a1);
            if (n < 0 || (size_t)n >= cap - used) return -1;
            used += (size_t)n;
            first = 0;
        } else {
            int n = snprintf(out + used, cap - used, ".%llu", (unsigned long long)arc);
            if (n < 0 || (size_t)n >= cap - used) return -1;
            used += (size_t)n;
        }
    }
    return (int)used;
}
