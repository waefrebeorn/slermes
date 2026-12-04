#include "sler_chain.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sler_b64.h"

#include "sler_ecc.h"
#include "sler_hash.h"
#include "sler_rsa.h"
#include "sler_names.h"
#include "sler_x509.h"

#define CHAIN_MAX_DEPTH 8

/* RFC 5280 time: seconds since the epoch, by way of days-from-civil, which avoids any library
 * dependency and is exact for every date the format can express. */
static int64_t days_from_civil(int64_t y, int64_t m, int64_t d) {
    y -= m <= 2;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int64_t yoe = y - era * 400;
    int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

int sler_x509_time_to_unix(const uint8_t *s, size_t len, int64_t *out) {
    if (!s || !out) return -1;
    /* Drop a trailing Z and anything after it (fractional seconds are not used in certificates). */
    size_t n = 0;
    while (n < len && s[n] >= '0' && s[n] <= '9') n++;

    int64_t year;
    size_t p;
    if (n == 12) {                      /* UTCTime: YYMMDDHHMMSS */
        int yy = (s[0] - '0') * 10 + (s[1] - '0');
        year = yy >= 50 ? 1900 + yy : 2000 + yy;
        p = 2;
    } else if (n == 14) {               /* GeneralizedTime: YYYYMMDDHHMMSS */
        year = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + (s[3] - '0');
        p = 4;
    } else {
        return -1;
    }

    int64_t f[5];
    for (int i = 0; i < 5; i++) {
        f[i] = (s[p] - '0') * 10 + (s[p + 1] - '0');
        p += 2;
    }
    int64_t month = f[0], day = f[1], hour = f[2], minute = f[3], second = f[4];
    if (month < 1 || month > 12 || day < 1 || day > 31) return -1;

    *out = days_from_civil(year, month, day) * 86400 + hour * 3600 + minute * 60 + second;
    return 0;
}

/* Verify `subject`'s signature using `issuer`'s public key, whichever algorithm pair they are. */
static int verify_signed_by(const sler_cert *subject, const sler_cert *issuer) {
    uint8_t hash[64];
    size_t hash_len;

    if (subject->sig_alg && strcmp(subject->sig_alg, "ecdsa-with-SHA256") == 0) {
        sler_sha256(subject->tbs, subject->tbs_len, hash);
        hash_len = 32;
    } else if (subject->sig_alg && strcmp(subject->sig_alg, "ecdsa-with-SHA384") == 0) {
        sler_sha384(subject->tbs, subject->tbs_len, hash);
        hash_len = 48;
    } else if (subject->sig_alg && strcmp(subject->sig_alg, "ecdsa-with-SHA512") == 0) {
        sler_sha512(subject->tbs, subject->tbs_len, hash);
        hash_len = 64;
    } else if (subject->sig_alg && strcmp(subject->sig_alg, "ecdsa-with-SHA1") == 0) {
        sler_sha1(subject->tbs, subject->tbs_len, hash);
        hash_len = 20;
    } else {
        /* RSA family: hand off to the PKCS#1 verifier, which knows the DigestInfo prefixes. */
        if (!issuer->is_rsa || !issuer->rsa_n || !issuer->rsa_e) return -1;
        return sler_cert_verify_with(subject, issuer->rsa_n, issuer->rsa_n_len,
                                     issuer->rsa_e, issuer->rsa_e_len) == 0 ? 0 : -1;
    }

    if (!issuer->is_ec || !issuer->ec_point) return -1;
    sler_ec_curve curve = sler_ec_curve_from_oid(issuer->ec_curve_oid);
    if (curve == SLER_EC_UNKNOWN) return -1;
    return sler_ecdsa_verify_point(curve, issuer->ec_point, issuer->ec_point_len, hash, hash_len,
                                   subject->sig, subject->sig_len) == 1 ? 0 : -1;
}

static int same_bytes(const uint8_t *a, size_t alen, const uint8_t *b, size_t blen) {
    return alen == blen && memcmp(a, b, alen) == 0;
}

int sler_chain_verify(const sler_chain_cert *chain, size_t chain_len,
                      const sler_chain_cert *anchors, size_t anchor_len,
                      int64_t now, char *why, size_t why_cap) {
    if (why && why_cap) why[0] = 0;
    if (!chain || chain_len == 0) {
        if (why) snprintf(why, why_cap, "empty chain");
        return -1;
    }
    if (!anchors || anchor_len == 0) {
        if (why) snprintf(why, why_cap, "no trust anchors");
        return -1;
    }
    if (chain_len > CHAIN_MAX_DEPTH) {
        if (why) snprintf(why, why_cap, "chain too long");
        return -1;
    }

    sler_cert certs[CHAIN_MAX_DEPTH];
    for (size_t i = 0; i < chain_len; i++) {
        if (sler_cert_parse(chain[i].der, chain[i].len, &certs[i]) != 0) {
            if (why) snprintf(why, why_cap, "chain certificate %zu does not parse", i);
            return -1;
        }
        int64_t nb, na;
        if (sler_x509_time_to_unix(certs[i].not_before, certs[i].not_before_len, &nb) != 0 ||
            sler_x509_time_to_unix(certs[i].not_after, certs[i].not_after_len, &na) != 0) {
            if (why) snprintf(why, why_cap, "chain certificate %zu has no usable validity window", i);
            return -1;
        }
        if (now < nb) {
            if (why) snprintf(why, why_cap, "certificate %zu is not valid yet", i);
            return -1;
        }
        if (now > na) {
            if (why) snprintf(why, why_cap, "certificate %zu has expired", i);
            return -1;
        }
    }

    /* A leaf that is itself an anchor is trusted (pinning). */
    for (size_t a = 0; a < anchor_len; a++)
        if (same_bytes(chain[0].der, chain[0].len, anchors[a].der, anchors[a].len)) return 0;

    /* Walk up: at each step find an issuer among the sent certificates, then among the anchors. */
    const sler_cert *current = &certs[0];
    const uint8_t *current_der = chain[0].der;
    size_t current_der_len = chain[0].len;

    for (int depth = 0; depth < CHAIN_MAX_DEPTH; depth++) {
        const sler_cert *next = NULL;
        const uint8_t *next_der = NULL;
        size_t next_der_len = 0;

        for (size_t i = 1; i < chain_len; i++) {
            if (same_bytes(current_der, current_der_len, chain[i].der, chain[i].len)) continue;
            if (!sler_x509_name_eq(current->issuer, current->issuer_len, certs[i].subject,
                                   certs[i].subject_len))
                continue;
            if (verify_signed_by(current, &certs[i]) != 0) continue;
            next = &certs[i];
            next_der = chain[i].der;
            next_der_len = chain[i].len;
            break;
        }

        /* Anchors are tried before continuing up the sent chain, and that order is what makes path
         * building correct rather than merely plausible: a server that sends its own root (example.com
         * does) would otherwise walk into a certificate whose issuer nobody trusts, while the trusted
         * root for the certificate *below* it sits unused in the store. The first step that both
         * matches an anchor's name and verifies with the anchor's key is the end of the path. */
        for (size_t a = 0; a < anchor_len; a++) {
            sler_cert anchor;
            if (sler_cert_parse(anchors[a].der, anchors[a].len, &anchor) != 0) continue;
            if (!sler_x509_name_eq(current->issuer, current->issuer_len, anchor.subject,
                                   anchor.subject_len))
                continue;
            if (verify_signed_by(current, &anchor) != 0) continue;
            return 0;
        }

        if (!next) {
            if (why) snprintf(why, why_cap, "no trusted issuer for certificate at depth %d", depth);
            return -1;
        }

        /* Reaching an anchor directly is the success case. */
        for (size_t a = 0; a < anchor_len; a++)
            if (same_bytes(next_der, next_der_len, anchors[a].der, anchors[a].len)) return 0;

        current = next;
        current_der = next_der;
        current_der_len = next_der_len;
    }

    if (why) snprintf(why, why_cap, "no path to a trust anchor");
    return -1;
}

int sler_chain_load_pem(const char *path, uint8_t **arena, size_t *arena_len,
                        sler_chain_cert *out, size_t max_certs, size_t *count) {
    if (!path || !arena || !out || !count) return -1;
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0) {
        fclose(f);
        return -1;
    }
    char *pem = malloc((size_t)size + 1);
    if (!pem) {
        fclose(f);
        return -1;
    }
    size_t got = fread(pem, 1, (size_t)size, f);
    pem[got] = 0;
    fclose(f);

    size_t cap = (size_t)size + 4096;
    uint8_t *mem = malloc(cap);
    if (!mem) {
        free(pem);
        return -1;
    }
    size_t used = 0, n = 0;
    const char *cursor = pem;
    for (;;) {
        const char *begin = strstr(cursor, "-----BEGIN CERTIFICATE-----");
        if (!begin) break;
        const char *end = strstr(begin, "-----END CERTIFICATE-----");
        if (!end) break;
        end += 26;
        uint8_t *der = mem + used;
        size_t der_len = cap - used;
        if (sler_pem_extract(begin, "CERTIFICATE", &der, &der_len) != 0) {
            cursor = end;
            continue;
        }
        if (n < max_certs) {
            out[n].der = der;
            out[n].len = der_len;
            n++;
            used += der_len;
        }
        cursor = end;
    }
    free(pem);
    if (n == 0) {
        free(mem);
        return -1;
    }
    *arena = mem;
    *arena_len = used;
    *count = n;
    return 0;
}
