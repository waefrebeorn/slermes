#ifndef SLER_TLS13_HANDSHAKE_H
#define SLER_TLS13_HANDSHAKE_H

/* TLS 1.3 client handshake (RFC 8446 section 4), driven over a byte stream the caller owns.
 *
 * Splitting the driver from the socket is deliberate: the driver reads and writes records and
 * everything above is testable by handing it a recording. The replay test in tools/ feeds it RFC
 * 8448's server flight and requires the client bytes it produces to be the trace's own -- the same
 * random, the same key, the same ClientHello and the same Finished.
 *
 * Supported today: x25519 key exchange, TLS_AES_128_GCM_SHA256, and rsa_pss_rsae_sha256 for the
 * server's CertificateVerify. Anything else is refused with a distinct code rather than shoehorned.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const uint8_t *data;
    size_t len;
    size_t pos;
} sler_tls13_in;

typedef struct {
    uint16_t cipher_suite;

    /* application traffic secrets, both directions */
    uint8_t client_app_secret[32];
    uint8_t server_app_secret[32];
    uint8_t exporter_master[32];
    uint8_t resumption_master[32];

    /* server application traffic key and IV, ready for the record layer with seq numbers */
    uint8_t server_key[16];
    uint8_t server_iv[12];
    uint8_t client_key[16];
    uint8_t client_iv[12];

    const uint8_t *cert_der;        /* points into the caller's input buffer */
    size_t cert_der_len;
} sler_tls13_session;

/* Result codes: 0 success; -1 malformed input; -2 verification failed; -3 unsupported parameter;
 * -4 transcript overflow or short buffer. */
int sler_tls13_client_handshake(sler_tls13_in *in,
                                const char *sni,
                                const uint8_t random[32],
                                const uint8_t client_private[32],
                                uint8_t *client_bytes, size_t cap, size_t *client_len,
                                sler_tls13_session *sess);

#ifdef __cplusplus
}
#endif

#endif
