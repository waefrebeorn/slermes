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

/* ------------------------------------------------------------------ X.501 name comparison */

/* Attribute values may be PrintableString in one certificate and UTF8String in another; they are the
 * same name. Compare decoded text, case-insensitively, with runs of spaces collapsed -- which is what
 * RFC 5280 section 7.1 asks for and what comparing raw DER gets wrong. */
static int decode_value(uint8_t tag, const uint8_t *v, size_t len, char *out, size_t cap) {
    size_t o = 0;
    if (tag == 0x1e) {                      /* BMPString: big-endian UTF-16 */
        for (size_t i = 0; i + 1 < len; i += 2) {
            unsigned cp = ((unsigned)v[i] << 8) | v[i + 1];
            if (cp < 0x80) {
                if (o + 1 < cap) out[o++] = (char)cp;
            } else if (cp < 0x800) {
                if (o + 2 < cap) {
                    out[o++] = (char)(0xc0 | (cp >> 6));
                    out[o++] = (char)(0x80 | (cp & 0x3f));
                }
            } else {
                if (o + 3 < cap) {
                    out[o++] = (char)(0xe0 | (cp >> 12));
                    out[o++] = (char)(0x80 | ((cp >> 6) & 0x3f));
                    out[o++] = (char)(0x80 | (cp & 0x3f));
                }
            }
        }
    } else {                                /* UTF8String, PrintableString, IA5String, T61String */
        for (size_t i = 0; i < len && o + 1 < cap; i++) out[o++] = (char)v[i];
    }
    out[o] = 0;
    return 0;
}

static int text_equal(const char *a, const char *b) {
    /* case-insensitive, space runs collapsed, leading/trailing spaces ignored */
    for (;;) {
        while (*a == ' ') a++;
        while (*b == ' ') b++;
        if (!*a || !*b) return !*a && !*b;
        char x = *a, y = *b;
        if (x >= 'A' && x <= 'Z') x = (char)(x - 'A' + 'a');
        if (y >= 'A' && y <= 'Z') y = (char)(y - 'A' + 'a');
        if (x != y) return 0;
        a++;
        b++;
    }
}

/* One RelativeDistinguishedName: a SET of AttributeTypeAndValue. Return 0 when the two sets hold the
 * same OIDs with equal values, in any order. */
static int rdn_equal(const uint8_t *a, size_t alen, const uint8_t *b, size_t blen) {
    size_t count = 0;
    const uint8_t *p = a, *end = a + alen;
    while (p < end) {
        uint8_t tag;
        const uint8_t *body, *next;
        size_t len;
        if (tlv(p, end, &tag, &body, &len, &next) != 0 || tag != TAG_SEQUENCE) return 0;
        p = next;
        const uint8_t *q = body, *qend = body + len;
        uint8_t t2;
        const uint8_t *oid, *on;
        size_t oid_len;
        if (tlv(q, qend, &t2, &oid, &oid_len, &on) != 0 || t2 != TAG_OID) return 0;
        uint8_t t3;
        const uint8_t *val, *vn;
        size_t val_len;
        if (tlv(on, qend, &t3, &val, &val_len, &vn) != 0) return 0;

        /* find the same OID in b */
        int found = 0;
        const uint8_t *r = b, *rend = b + blen;
        while (r < rend && !found) {
            uint8_t t4;
            const uint8_t *rbody, *rnext;
            size_t rlen;
            if (tlv(r, rend, &t4, &rbody, &rlen, &rnext) != 0 || t4 != TAG_SEQUENCE) return 0;
            r = rnext;
            uint8_t t5;
            const uint8_t *roid, *ron;
            size_t roid_len;
            if (tlv(rbody, rbody + rlen, &t5, &roid, &roid_len, &ron) != 0 || t5 != TAG_OID) continue;
            if (roid_len != oid_len || memcmp(roid, oid, oid_len) != 0) continue;
            uint8_t t6;
            const uint8_t *rval, *rvn;
            size_t rval_len;
            if (tlv(ron, rbody + rlen, &t6, &rval, &rval_len, &rvn) != 0) continue;
            char va[512], vb[512];
            decode_value(t3, val, val_len, va, sizeof va);
            decode_value(t6, rval, rval_len, vb, sizeof vb);
            found = text_equal(va, vb);
        }
        if (!found) return 0;
        count++;
    }
    return count > 0;
}

int sler_x509_name_eq(const uint8_t *a, size_t alen, const uint8_t *b, size_t blen) {
    if (!a || !b) return 0;
    if (alen == blen && memcmp(a, b, alen) == 0) return 1;      /* the common case, exactly equal DER */

    uint8_t tag;
    const uint8_t *ab, *an, *bb, *bn2;
    size_t al, bl;
    if (tlv(a, a + alen, &tag, &ab, &al, &an) != 0 || tag != TAG_SEQUENCE) return 0;
    if (tlv(b, b + blen, &tag, &bb, &bl, &bn2) != 0 || tag != TAG_SEQUENCE) return 0;

    const uint8_t *p = ab, *pend = ab + al;
    const uint8_t *q = bb, *qend = bb + bl;
    while (p < pend || q < qend) {
        if (p >= pend || q >= qend) return 0;
        uint8_t t1, t2;
        const uint8_t *rb, *rn, *sb, *sn;
        size_t rl, sl;
        if (tlv(p, pend, &t1, &rb, &rl, &rn) != 0 || t1 != TAG_SET) return 0;
        if (tlv(q, qend, &t2, &sb, &sl, &sn) != 0 || t2 != TAG_SET) return 0;
        if (!rdn_equal(rb, rl, sb, sl)) return 0;
        p = rn;
        q = sn;
    }
    return 1;
}
