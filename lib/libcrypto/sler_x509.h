#ifndef SLER_X509_H
#define SLER_X509_H

/* Certificate parsing and signature verification.
 *
 * This reads X.509 v3 certificates with RSA keys -- what a CA bundle contains and what a TLS
 * handshake is handed. It does not build chains, check name constraints or enforce validity dates;
 * those are policy, and they belong with the caller that has a reason to care. What it does do is
 * verify a certificate's signature against a given public key, which is the part that has to be
 * exact. */

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const uint8_t *raw;
    size_t raw_len;

    const uint8_t *tbs;          /* the signed bytes: TBSCertificate, tag and length included */
    size_t tbs_len;
    int version;

    const uint8_t *serial;
    size_t serial_len;

    const char *sig_alg;         /* "sha256WithRSAEncryption", "sha1WithRSAEncryption" or NULL */
    const uint8_t *sig;
    size_t sig_len;

    const uint8_t *issuer;
    size_t issuer_len;           /* raw DER of the Name */
    const uint8_t *subject;
    size_t subject_len;

    const uint8_t *not_before;
    size_t not_before_len;       /* raw UTCTime/GeneralizedTime body */
    const uint8_t *not_after;
    size_t not_after_len;

    int is_rsa;
    const uint8_t *rsa_n;
    size_t rsa_n_len;
    const uint8_t *rsa_e;
    size_t rsa_e_len;
} sler_cert;

int sler_cert_parse(const uint8_t *der, size_t len, sler_cert *out);

/* Verifies this certificate's signature using the issuer's RSA public key. Returns 0 if valid. */
int sler_cert_verify_with(const sler_cert *cert, const uint8_t *n_be, size_t n_len,
                          const uint8_t *e_be, size_t e_len);

/* 1 when the certificate is self-issued (issuer DER equals subject DER), which is the property a
 * root in a bundle has. */
int sler_cert_is_self_issued(const sler_cert *cert);

#endif
