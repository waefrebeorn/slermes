#ifndef SLER_CHAIN_H
#define SLER_CHAIN_H

/* Certificate chain verification: does this leaf reach a trusted anchor?
 *
 * This is the part that separates "the peer holds the key in this certificate" (what the handshake's
 * CertificateVerify proves) from "this certificate is the host you meant to talk to" (what a chain to a
 * trusted root proves). Without it a TLS connection is encrypted to whoever answered first.
 *
 * The algorithm is path building from the leaf: at each step find a certificate whose subject equals
 * the current issuer and whose key verifies the current signature, preferring certificates the server
 * sent and falling back to the trust store, and accept only when a certificate's DER matches an anchor
 * exactly -- which is what a trust store is, not a second opinion about who signed what.
 *
 * Not implemented, and therefore not claimed: name constraints, policy constraints, revocation.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const uint8_t *der;
    size_t len;
} sler_chain_cert;

/* Parse a UTCTime ("YYMMDDHHMMSSZ") or GeneralizedTime ("YYYYMMDDHHMMSSZ") body into seconds since
 * the Unix epoch. Returns 0 on success. */
int sler_x509_time_to_unix(const uint8_t *s, size_t len, int64_t *out);

/* Verify chain[0] (the leaf) up to one of the anchors, at time `now` (seconds since the epoch).
 * Returns 0 when a path to an anchor exists, -1 when it does not; on failure `why` receives a short
 * reason ("expired leaf", "no issuer for ...", "signature mismatch"). */
int sler_chain_verify(const sler_chain_cert *chain, size_t chain_len,
                      const sler_chain_cert *anchors, size_t anchor_len,
                      int64_t now, char *why, size_t why_cap);

/* Load every CERTIFICATE block in a PEM bundle (a trust store, or a captured chain). The DER bytes
 * live in *arena, which the caller frees; the entries point into it. */
int sler_chain_load_pem(const char *path, uint8_t **arena, size_t *arena_len,
                        sler_chain_cert *out, size_t max_certs, size_t *count);

#ifdef __cplusplus
}
#endif

#endif
