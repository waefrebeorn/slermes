/* DER walking for the two certificate fields a TLS client must police itself: the names a
 * certificate is valid for, and the subject it claims.
 *
 * Kept in its own file because both are read out of the raw certificate rather than the parsed
 * summary, and because a wrong answer here is invisible: a certificate for the wrong host still
 * verifies cryptographically. Every branch below is boundaries-checked, since these bytes come
 * straight off the network.
 */
#include "sler_names.h"

#include <string.h>

#define TAG_INTEGER 0x02
#define TAG_OID 0x06
#define TAG_OCTET 0x04
#define TAG_BOOLEAN 0x01
#define TAG_SEQUENCE 0x30
#define TAG_SET 0x31
#define TAG_CTX_3 0xA3
#define TAG_DNS_NAME 0x82           /* [2] GeneralName, implicit tag: dNSName */

/* One TLV: body and next pointer, with every length form checked against the buffer end. */
static int tlv(const uint8_t *p, const uint8_t *end, uint8_t *tag,
               const uint8_t **body, size_t *len, const uint8_t **next) {
    if (p >= end) return -1;
    uint8_t t = *p++;
    if (p >= end) return -1;
    size_t n = *p++;
    if (n & 0x80) {
        size_t bytes = n & 0x7f;
        if (bytes == 0 || bytes > 4) return -1;
        if ((size_t)(end - p) < bytes) return -1;
        n = 0;
        for (size_t i = 0; i < bytes; i++) n = (n << 8) | p[i];
        p += bytes;
    }
    if ((size_t)(end - p) < n) return -1;
    *tag = t;
    *body = p;
    *len = n;
    *next = p + n;
    return 0;
}

/* The TBSCertificate body: raw points at the outer SEQUENCE of the certificate. */
static int tbs_body(const sler_cert *cert, const uint8_t **body, const uint8_t **end) {
    uint8_t tag;
    const uint8_t *b, *n;
    size_t len;
    const uint8_t *p = cert->raw;
    const uint8_t *pe = cert->raw + cert->raw_len;
    if (tlv(p, pe, &tag, &b, &len, &n) != 0) return -1;
    if (tag != TAG_SEQUENCE) return -1;
    /* Inside: tbsCertificate is the first element and must be a SEQUENCE. */
    if (tlv(b, b + len, &tag, &b, &len, &n) != 0) return -1;
    if (tag != TAG_SEQUENCE) return -1;
    *body = b;
    *end = b + len;
    return 0;
}

/* Walk the extensions list, calling back for [3] EXPLICIT extensions. */
static int find_san_extension(const sler_cert *cert, const uint8_t **value, size_t *value_len) {
    const uint8_t *p, *end;
    if (tbs_body(cert, &p, &end) != 0) return -1;

    /* Fields before the extensions: version [0], serial, signature alg, issuer, validity, subject,
     * subjectPublicKeyInfo -- and the extensions come last, so scan the children for [3]. */
    while (p < end) {
        uint8_t tag;
        const uint8_t *b, *n;
        size_t len;
        if (tlv(p, end, &tag, &b, &len, &n) != 0) return -1;
        p = n;
        if (tag != TAG_CTX_3) continue;

        /* [3] wraps SEQUENCE OF Extension */
        uint8_t t2;
        const uint8_t *eb, *en;
        size_t elen;
        if (tlv(b, b + len, &t2, &eb, &elen, &en) != 0 || t2 != TAG_SEQUENCE) continue;

        const uint8_t *e = eb, *ee = eb + elen;
        while (e < ee) {
            uint8_t t3;
            const uint8_t *sb, *sn;
            size_t slen;
            if (tlv(e, ee, &t3, &sb, &slen, &sn) != 0 || t3 != TAG_SEQUENCE) return -1;
            e = sn;

            const uint8_t *q = sb, *qe = sb + slen;
            uint8_t t4;
            const uint8_t *ob, *on;
            size_t olen;
            if (tlv(q, qe, &t4, &ob, &olen, &on) != 0 || t4 != TAG_OID) continue;
            q = on;
            int is_san = olen == 3 && ob[0] == 0x55 && ob[1] == 0x1d && ob[2] == 0x11;

            /* skip critical BOOLEAN if present */
            if (q < qe) {
                uint8_t t5;
                const uint8_t *bb, *bn;
                size_t blen;
                if (tlv(q, qe, &t5, &bb, &blen, &bn) == 0 && t5 == TAG_BOOLEAN) q = bn;
            }
            uint8_t t6;
            const uint8_t *vb, *vn;
            size_t vlen;
            if (tlv(q, qe, &t6, &vb, &vlen, &vn) != 0 || t6 != TAG_OCTET) continue;
            if (is_san) {
                *value = vb;
                *value_len = vlen;
                return 0;
            }
        }
    }
    return -1;
}

/* Case-insensitive compare of a name body against a host string. */
static int ci_equal(const uint8_t *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned char x = a[i];
        unsigned char y = (unsigned char)b[i];
        if (x >= 'A' && x <= 'Z') x = (unsigned char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (unsigned char)(y - 'A' + 'a');
        if (x != y) return 0;
    }
    return 1;
}

/* Compare against one dNSName entry. A wildcard is allowed only as the entire leftmost label and it
 * matches exactly one label -- never zero, never a dot. */
static int name_matches(const uint8_t *name, size_t name_len, const char *host) {
    if (name_len >= 2 && name[0] == '*' && name[1] == '.') {
        const char *dot = strchr(host, '.');
        if (!dot) return 0;
        /* The first label must be non-empty: "*." must not match something like ".example.com". */
        if (dot == host) return 0;
        size_t suffix_len = name_len - 1;               /* the part starting at the dot */
        if (strlen(dot) != suffix_len) return 0;
        return ci_equal(name + 1, dot, suffix_len);
    }
    if (name_len != strlen(host)) return 0;
    return ci_equal(name, host, name_len);
}

/* The subject's CN, as a last resort when a certificate carries no SAN (RFC 6125 section 6.4.4). */
static int subject_cn(const sler_cert *cert, const uint8_t **cn, size_t *cn_len) {
    const uint8_t *p = cert->subject;
    const uint8_t *end = cert->subject + cert->subject_len;
    uint8_t tag;
    const uint8_t *b, *n;
    size_t len;

    if (tlv(p, end, &tag, &b, &len, &n) != 0 || tag != TAG_SEQUENCE) return -1;
    const uint8_t *s = b, *se = b + len;
    while (s < se) {
        uint8_t t2;
        const uint8_t *sb, *sn;
        size_t slen;
        if (tlv(s, se, &t2, &sb, &slen, &sn) != 0 || t2 != TAG_SET) return -1;
        s = sn;

        const uint8_t *r = sb, *re = sb + slen;
        while (r < re) {
            uint8_t t3;
            const uint8_t *ab, *an;
            size_t alen;
            if (tlv(r, re, &t3, &ab, &alen, &an) != 0 || t3 != TAG_SEQUENCE) return -1;
            r = an;

            const uint8_t *q = ab, *qe = ab + alen;
            uint8_t t4;
            const uint8_t *ob, *on;
            size_t olen;
            if (tlv(q, qe, &t4, &ob, &olen, &on) != 0 || t4 != TAG_OID) continue;
            if (!(olen == 3 && ob[0] == 0x55 && ob[1] == 0x04 && ob[2] == 0x03)) continue;
            q = on;
            uint8_t t5;
            const uint8_t *vb, *vn;
            size_t vlen;
            if (tlv(q, qe, &t5, &vb, &vlen, &vn) != 0) return -1;
            *cn = vb;
            *cn_len = vlen;
            return 0;
        }
    }
    return -1;
}

int sler_cert_matches_host(const sler_cert *cert, const char *host) {
    if (!cert || !host || !*host) return 0;

    const uint8_t *san = NULL;
    size_t san_len = 0;
    if (find_san_extension(cert, &san, &san_len) == 0) {
        uint8_t tag;
        const uint8_t *b, *n;
        size_t len;
        if (tlv(san, san + san_len, &tag, &b, &len, &n) == 0 && tag == TAG_SEQUENCE) {
            const uint8_t *g = b, *ge = b + len;
            while (g < ge) {
                uint8_t t2;
                const uint8_t *gb, *gn;
                size_t glen;
                if (tlv(g, ge, &t2, &gb, &glen, &gn) != 0) return 0;
                g = gn;
                if (t2 == TAG_DNS_NAME && name_matches(gb, glen, host)) return 1;
            }
            /* A SAN with names but no match is a refusal: the CN must not be consulted, or a
             * certificate for a.example.com could claim b.example.com through its subject. */
            return 0;
        }
    }

    const uint8_t *cn = NULL;
    size_t cn_len = 0;
    if (subject_cn(cert, &cn, &cn_len) != 0) return 0;
    return name_matches(cn, cn_len, host);
}
