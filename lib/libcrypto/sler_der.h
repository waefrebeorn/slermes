#ifndef SLER_DER_H
#define SLER_DER_H

/* Just enough DER to read keys and certificates: TLV walking, plus the tags the tree needs.
 *
 * No indefinite lengths (DER forbids them), no BER, no constructed-string folding. A parser that
 * accepted a little more than DER would accept a certificate OpenSSL would reject, which is the
 * wrong direction for anything that will eventually check signatures. */

#include <stddef.h>
#include <stdint.h>

typedef struct {
    const uint8_t *p;
    size_t len;
} der;

#define DER_INTEGER      0x02
#define DER_BIT_STRING   0x03
#define DER_OCTET_STRING 0x04
#define DER_NULL         0x05
#define DER_OID          0x06
#define DER_UTF8_STRING  0x0c
#define DER_PRINTABLE_STRING 0x13
#define DER_IA5_STRING   0x16
#define DER_UTCTIME      0x17
#define DER_GENERALIZEDTIME 0x18
#define DER_SEQUENCE     0x30
#define DER_SET          0x31
#define DER_CTX0         0xa0
#define DER_CTX3         0xa3

int der_read_tlv(der *d, uint8_t *tag, const uint8_t **body, size_t *body_len);
int der_expect(der *d, uint8_t want, const uint8_t **body, size_t *body_len);
int der_peek_tag(const der *d, uint8_t *tag);

/* Compares an OID body against a dotted string, e.g. "1.2.840.113549.1.1.11". */
int der_oid_equals(const uint8_t *oid, size_t oid_len, const char *dotted);

/* Renders an OID body as a dotted string; returns the length written or -1. */
int der_oid_to_string(const uint8_t *oid, size_t oid_len, char *out, size_t cap);

#endif
