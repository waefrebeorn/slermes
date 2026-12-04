#ifndef SLER_NAMES_H
#define SLER_NAMES_H

/* Does this certificate name this host?
 *
 * The cryptographic checks answer "who holds this key"; this answers "is this certificate for the
 * host I dialled". A client that skips it accepts any certificate any trusted CA ever issued, which is
 * the same as having no trust store at all.
 *
 * Rules (RFC 6125): subjectAltName dNSName entries win outright when present, a single leftmost
 * "*." label matches exactly one label, comparison is case-insensitive, and the subject CN is
 * consulted only when the certificate has no subjectAltName at all.
 */

#include "sler_x509.h"

#ifdef __cplusplus
extern "C" {
#endif

int sler_cert_matches_host(const sler_cert *cert, const char *host);

/* X.501 name equality: same RDNs, same attribute values, whatever string encoding each
 * certificate happened to use. Raw DER comparison is not enough across issuers. */
int sler_x509_name_eq(const uint8_t *a, size_t alen, const uint8_t *b, size_t blen);

#ifdef __cplusplus
}
#endif

#endif
