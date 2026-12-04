#ifndef SLER_TLS13_HANDSHAKE_H
#define SLER_TLS13_HANDSHAKE_H

/* TLS 1.3 client handshake (RFC 8446 section 4), driven over a byte stream the caller owns.
 *
 * The driver talks to an io interface rather than to a socket, which is what makes it testable: the
 * replay test hands it RFC 8448's server flight through a memory io and requires the bytes written
 * back to be the trace's own ClientHello and Finished. The same driver runs over Winsock in
 * tools/tls13_probe.c without changing a line.
 *
 * Suites: TLS_AES_128_GCM_SHA256, TLS_AES_256_GCM_SHA384 and TLS_CHACHA20_POLY1305_SHA256.
 * CertificateVerify: rsa_pss_rsae_sha256 and the ECDSA P-256/P-384/P-521 schemes.
 * Anything else is refused with a distinct code rather than shoehorned.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* Read exactly one complete TLS record into buf, header included, and set *got to its length.
     * Returns 0 on success, -1 on error or clean EOF. */
    int (*read_record)(void *ctx, uint8_t *buf, size_t cap, size_t *got);
    /* Write len bytes or fail; a short write is an error, not a partial success. */
    int (*write_all)(void *ctx, const uint8_t *buf, size_t len);
    void *ctx;
} sler_tls13_io;

#define SLER_TLS13_MAX_HASH 48
#define SLER_TLS13_MAX_KEY 32
#define SLER_TLS13_MAX_CHAIN 4
#define SLER_TLS13_CERT_MAX 4096

typedef struct {
    uint16_t cipher_suite;
    size_t hash_len;                /* 32 for SHA-256 suites, 48 for SHA-384 */
    size_t key_len;                 /* 16 or 32 */

    uint8_t client_app_secret[SLER_TLS13_MAX_HASH];
    uint8_t server_app_secret[SLER_TLS13_MAX_HASH];
    uint8_t exporter_master[SLER_TLS13_MAX_HASH];
    uint8_t resumption_master[SLER_TLS13_MAX_HASH];

    /* ready for the record layer; the caller owns the sequence numbers */
    uint8_t server_key[SLER_TLS13_MAX_KEY];
    uint8_t server_iv[12];
    uint8_t client_key[SLER_TLS13_MAX_KEY];
    uint8_t client_iv[12];

    /* The peer's chain, copied out of the record buffer: that buffer is reorganised as messages are
     * consumed, so a pointer into it does not survive the next record. cert_der is certs[0], kept
     * under its old name for callers that only want the leaf. */
    uint8_t cert_store[SLER_TLS13_MAX_CHAIN][SLER_TLS13_CERT_MAX];
    const uint8_t *certs[SLER_TLS13_MAX_CHAIN];
    size_t cert_lens[SLER_TLS13_MAX_CHAIN];
    size_t cert_count;
    const uint8_t *cert_der;
    size_t cert_der_len;
} sler_tls13_session;

/* Result codes: 0 success; -1 malformed input; -2 verification failed; -3 unsupported parameter;
 * -4 transcript overflow or short buffer. */
int sler_tls13_client_handshake(sler_tls13_io *io,
                                const char *sni,
                                const uint8_t random[32],
                                const uint8_t client_private[32],
                                sler_tls13_session *sess);

/* ------------------------------------------------------------------ memory io, for tests */

typedef struct {
    uint8_t *out;                   /* captured writes */
    size_t out_cap;
    size_t out_len;
    const uint8_t *in;              /* the recorded server bytes */
    size_t in_len;
    size_t in_pos;
} sler_tls13_mem_io;

void sler_tls13_mem_io_init(sler_tls13_io *io, sler_tls13_mem_io *mem);

#ifdef __cplusplus
}
#endif

#endif
