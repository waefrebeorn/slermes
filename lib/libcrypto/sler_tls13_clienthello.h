#ifndef SLER_TLS13_CLIENTHELLO_H
#define SLER_TLS13_CLIENTHELLO_H

/* TLS 1.3 ClientHello construction (RFC 8446 section 4.1.2).
 *
 * The extension set and their order are chosen to match what a mainstream TLS 1.3 client sends, not
 * the minimum the RFC allows: servers are more likely to pick a compatible cipher suite and group
 * when the offer looks ordinary, and renegotiation_info is included because some middleboxes and
 * older servers treat its absence as an error.
 *
 * Note: the record is not sealed here -- a ClientHello travels in a plaintext handshake record,
 * because no keys exist yet.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint8_t random[32];             /* 32 bytes of entropy; also the downgrade-protection sentinel */
    const char *sni;                /* server name, or NULL to omit the extension */
    const uint8_t *session_id;      /* compatibility session id, or NULL */
    size_t session_id_len;
    const uint8_t x25519_public[32];/* our ephemeral key share */
} sler_tls13_clienthello;

/* Writes a complete ClientHello handshake message (4-byte handshake header included).
 * Returns 0, or -1 when cap is too small. */
int sler_tls13_build_clienthello(const sler_tls13_clienthello *ch,
                                 uint8_t *out, size_t cap, size_t *out_len);

#ifdef __cplusplus
}
#endif

#endif
