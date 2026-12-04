#ifndef SLER_TLS13_SERVERHELLO_H
#define SLER_TLS13_SERVERHELLO_H

/* ServerHello parsing (RFC 8446 section 4.1.3).
 *
 * Everything here is adversary-facing: the message arrives from the network before any key exists, so
 * every length is checked against the bytes actually present and every refusal is explicit. A parser
 * that trusts a nested length is how a handshake turns into an out-of-bounds read.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SLER_TLS13_HRR_RANDOM \
    "\xcf\x21\xad\x74\xe5\x9a\x61\x11\xbe\x1d\x8c\x02\x1e\x65\xb8\x91" \
    "\xc2\xa2\x11\x16\x7a\xbb\x8c\x5e\x07\x9e\x09\xe2\xc8\xa8\x33\x9c"

typedef struct {
    uint8_t  random[32];
    uint8_t  session_id[32];
    size_t   session_id_len;
    uint16_t cipher_suite;
    uint16_t supported_version;     /* from extension 43; 0 when absent */
    uint16_t key_share_group;
    uint8_t  key_share[64];
    size_t   key_share_len;
    int      is_hello_retry_request;
} sler_tls13_serverhello;

/* Parses a complete ServerHello handshake message (4-byte handshake header included). Returns 0, or
 * -1 when the message is malformed or does not contain what a 1.3 handshake needs. */
int sler_tls13_parse_serverhello(const uint8_t *msg, size_t len, sler_tls13_serverhello *out);

#ifdef __cplusplus
}
#endif

#endif
