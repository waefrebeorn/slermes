/* X.509 certificate parsing and RSA signature verification.
 *
 * The parse is deliberately strict about structure: a certificate that does not lay out exactly as
 * RFC 5280 says is rejected, because the alternative is verifying a signature over bytes other than
 * the ones the signature was computed on.
 *
 * What is checked when verifying: the DigestInfo prefix matches the signature algorithm, the EM
 * padding has the required 00 01 ff..ff 00 form, and the digest equals the hash of the TBSCertificate
 * bytes as they appear in the input. Nothing is re-encoded first -- re-encoding is where signature
 * checks silently diverge from the signer.
 */

#include "sler_x509.h"

#include <string.h>

#include "sler_der.h"
#include "sler_hash.h"
#include "sler_rsa.h"

/* DigestInfo prefixes (RFC 8017 A.2.4 / A.2.2). */
static const uint8_t DI_SHA256[19] = {
    0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01,
    0x05, 0x00, 0x04, 0x20
};
static const uint8_t DI_SHA384[19] = {
    0x30, 0x41, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x02,
    0x05, 0x00, 0x04, 0x30
};
static const uint8_t DI_SHA512[19] = {
    0x30, 0x51, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x03,
    0x05, 0x00, 0x04, 0x40
};
static const uint8_t DI_SHA1[15] = {
    0x30, 0x21, 0x30, 0x09, 0x06, 0x05, 0x2b, 0x0e, 0x03, 0x02, 0x1a, 0x05, 0x00, 0x04, 0x14
};

/* The parameter is not named `der`: that would shadow the DER cursor type this function needs. */
int sler_cert_parse(const uint8_t *der_bytes, size_t len, sler_cert *out) {
    if (!der_bytes || !out || len < 2) return -1;
    memset(out, 0, sizeof *out);
    out->raw = der_bytes;
    out->raw_len = len;
    out->version = 1;

    der outer = { der_bytes, len };
    const uint8_t *cert_body;
    size_t cert_body_len;
    if (der_expect(&outer, DER_SEQUENCE, &cert_body, &cert_body_len) != 0) return -1;

    der cert = { cert_body, cert_body_len };

    /* TBSCertificate: keep the raw bytes, tag and length included, because those are what was signed */
    const uint8_t *tbs_body;
    size_t tbs_body_len;
    {
        der tbs_outer = cert;
        uint8_t tag;
        const uint8_t *body;
        size_t body_len;
        if (der_read_tlv(&tbs_outer, &tag, &body, &body_len) != 0) return -1;
        if (tag != DER_SEQUENCE) return -1;
        size_t header = (size_t)(body - cert.p);
        if (header + body_len > cert.len) return -1;
        out->tbs = cert.p;
        out->tbs_len = header + body_len;
        tbs_body = body;
        tbs_body_len = body_len;
        cert.p += header + body_len;
        cert.len -= header + body_len;
    }

    /* signatureAlgorithm */
    const uint8_t *alg_body;
    size_t alg_body_len;
    if (der_expect(&cert, DER_SEQUENCE, &alg_body, &alg_body_len) != 0) return -1;
    {
        der alg = { alg_body, alg_body_len };
        const uint8_t *oid;
        size_t oid_len;
        if (der_expect(&alg, DER_OID, &oid, &oid_len) != 0) return -1;
        if (der_oid_equals(oid, oid_len, "1.2.840.113549.1.1.11")) out->sig_alg = "sha256WithRSAEncryption";
        else if (der_oid_equals(oid, oid_len, "1.2.840.113549.1.1.12")) out->sig_alg = "sha384WithRSAEncryption";
        else if (der_oid_equals(oid, oid_len, "1.2.840.113549.1.1.13")) out->sig_alg = "sha512WithRSAEncryption";
        else if (der_oid_equals(oid, oid_len, "1.2.840.113549.1.1.5")) out->sig_alg = "sha1WithRSAEncryption";
        else out->sig_alg = NULL;
    }

    /* signatureValue: BIT STRING, first byte counts unused bits */
    const uint8_t *sig_bits;
    size_t sig_bits_len;
    if (der_expect(&cert, DER_BIT_STRING, &sig_bits, &sig_bits_len) != 0) return -1;
    if (sig_bits_len < 2 || sig_bits[0] != 0) return -1;
    out->sig = sig_bits + 1;
    out->sig_len = sig_bits_len - 1;

    /* ---- TBSCertificate fields ---- */
    der tbs = { tbs_body, tbs_body_len };
    uint8_t tag;
    const uint8_t *field;
    size_t field_len;

    if (der_read_tlv(&tbs, &tag, &field, &field_len) != 0) return -1;
    if (tag == DER_CTX0) {                       /* [0] EXPLICIT version */
        der v = { field, field_len };
        if (der_expect(&v, DER_INTEGER, &field, &field_len) != 0) return -1;
        out->version = field_len ? field[field_len - 1] + 1 : 1;
        if (der_read_tlv(&tbs, &tag, &field, &field_len) != 0) return -1;
    }
    if (tag != DER_INTEGER) return -1;
    out->serial = field;
    out->serial_len = field_len;

    if (der_expect(&tbs, DER_SEQUENCE, &field, &field_len) != 0) return -1;   /* signature */
    if (der_expect(&tbs, DER_SEQUENCE, &out->issuer, &out->issuer_len) != 0) return -1;
    if (der_expect(&tbs, DER_SEQUENCE, &field, &field_len) != 0) return -1;   /* validity */
    {
        der validity = { field, field_len };
        if (der_read_tlv(&validity, &tag, &out->not_before, &out->not_before_len) != 0) return -1;
        if (der_read_tlv(&validity, &tag, &out->not_after, &out->not_after_len) != 0) return -1;
    }
    if (der_expect(&tbs, DER_SEQUENCE, &out->subject, &out->subject_len) != 0) return -1;

    /* subjectPublicKeyInfo */
    const uint8_t *spki_body;
    size_t spki_body_len;
    if (der_expect(&tbs, DER_SEQUENCE, &spki_body, &spki_body_len) != 0) return -1;
    {
        der spki = { spki_body, spki_body_len };
        const uint8_t *alg;
        size_t alg_len;
        if (der_expect(&spki, DER_SEQUENCE, &alg, &alg_len) != 0) return -1;
        der alg_d = { alg, alg_len };
        const uint8_t *oid;
        size_t oid_len;
        if (der_expect(&alg_d, DER_OID, &oid, &oid_len) != 0) return -1;
        int rsa = der_oid_equals(oid, oid_len, "1.2.840.113549.1.1.1");
        const uint8_t *bits;
        size_t bits_len;
        if (der_expect(&spki, DER_BIT_STRING, &bits, &bits_len) != 0) return -1;
        if (bits_len < 2 || bits[0] != 0) return -1;
        if (rsa) {
            der key = { bits + 1, bits_len - 1 };
            if (der_expect(&key, DER_SEQUENCE, &field, &field_len) != 0) return -1;
            der rsa_seq = { field, field_len };
            if (der_read_tlv(&rsa_seq, &tag, &out->rsa_n, &out->rsa_n_len) != 0) return -1;
            if (tag != DER_INTEGER) return -1;
            if (der_read_tlv(&rsa_seq, &tag, &out->rsa_e, &out->rsa_e_len) != 0) return -1;
            if (tag != DER_INTEGER) return -1;
            out->is_rsa = 1;
        }
    }
    return 0;
}

int sler_cert_is_self_issued(const sler_cert *cert) {
    if (!cert || !cert->issuer || !cert->subject) return 0;
    return cert->issuer_len == cert->subject_len &&
           memcmp(cert->issuer, cert->subject, cert->issuer_len) == 0;
}

int sler_cert_verify_with(const sler_cert *cert, const uint8_t *n_be, size_t n_len,
                          const uint8_t *e_be, size_t e_len) {
    if (!cert || !cert->tbs || !cert->sig) return -1;

    uint8_t hash[64];
    const uint8_t *di;
    size_t di_len, hash_len;

    if (cert->sig_alg && strcmp(cert->sig_alg, "sha256WithRSAEncryption") == 0) {
        sler_sha256(cert->tbs, cert->tbs_len, hash);
        di = DI_SHA256;
        di_len = sizeof DI_SHA256;
        hash_len = 32;
    } else if (cert->sig_alg && strcmp(cert->sig_alg, "sha384WithRSAEncryption") == 0) {
        sler_sha384(cert->tbs, cert->tbs_len, hash);
        di = DI_SHA384;
        di_len = sizeof DI_SHA384;
        hash_len = 48;
    } else if (cert->sig_alg && strcmp(cert->sig_alg, "sha512WithRSAEncryption") == 0) {
        sler_sha512(cert->tbs, cert->tbs_len, hash);
        di = DI_SHA512;
        di_len = sizeof DI_SHA512;
        hash_len = 64;
    } else if (cert->sig_alg && strcmp(cert->sig_alg, "sha1WithRSAEncryption") == 0) {
        sler_sha1(cert->tbs, cert->tbs_len, hash);
        di = DI_SHA1;
        di_len = sizeof DI_SHA1;
        hash_len = 20;
    } else {
        return -1;      /* an algorithm this code cannot check is not a pass */
    }

    return sler_rsa_verify_pkcs1(n_be, n_len, e_be, e_len, hash, hash_len, di, di_len,
                                 cert->sig, cert->sig_len);
}
