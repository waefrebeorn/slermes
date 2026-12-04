#ifndef SLER_TLS12_H
#define SLER_TLS12_H

/* TLS 1.2 ECDHE client (RFC 5246 + RFC 8422 + RFC 7905), driven over a byte stream the caller owns.
 *
 * Why this exists: registry.npmjs.org negotiates TLS 1.2 / ECDHE-ECDSA-CHACHA20-POLY1305 and nothing
 * else (measured with s_client: "Protocol version: TLSv1.2"). A 1.3-only client cannot reach it, and
 * npm is not an outlier -- several registry and CI endpoints still pin 1.2.
 *
 * Scope, deliberately narrow so nothing is half-implemented:
 *   key exchange   ECDHE over x25519 only (advertised first; secp256r1 is refused with -3)
 *   suites         0xCCA9 ECDHE-ECDSA-CHACHA20-POLY1305   0xCCA8 ECDHE-RSA-CHACHA20-POLY1305
 *                  0xC02B ECDHE-ECDSA-AES128-GCM-SHA256   0xC02F ECDHE-RSA-AES128-GCM-SHA256
 *   PRF            P_SHA256 (all four suites default toSHA-256 in 1.2)
 *   extensions     SNI, supported_groups, ec_point_formats, signature_algorithms, ALPN,
 *                  extended_master_secret (honoured when echoed), renegotiation_info
 * No renegotiation, no session resumption, no compression: each is refused rather than approximated.
 *
 * The driver talks to an io interface, not a socket, so the same code runs over Winsock and against
 * recorded bytes.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* Read exactly one complete TLS record (header included) into buf; *got is its length.
     * Returns 0 on success, -1 on error or clean EOF. */
    int (*read_record)(void *ctx, uint8_t *buf, size_t cap, size_t *got);
    int (*write_all)(void *ctx, const uint8_t *buf, size_t len);
    void *ctx;
} sler_tls12_io;

#define SLER_TLS12_MAX_CHAIN 4
#define SLER_TLS12_CERT_MAX 4096
#define SLER_TLS12_MAX_KEY 32

typedef struct {
    uint16_t suite;
    int is_chacha;                       /* 1 = ChaCha20-Poly1305, 0 = AES-GCM */
    int hash384;                         /* AES-256-GCM suites are *_SHA384 */
    uint8_t master[48];
    uint8_t client_key[SLER_TLS12_MAX_KEY];
    uint8_t server_key[SLER_TLS12_MAX_KEY];
    uint8_t client_iv[12];               /* 4 bytes used for GCM, 12 for ChaCha */
    uint8_t server_iv[12];
    size_t key_len;

    uint8_t cert_store[SLER_TLS12_MAX_CHAIN][SLER_TLS12_CERT_MAX];
    const uint8_t *certs[SLER_TLS12_MAX_CHAIN];
    size_t cert_lens[SLER_TLS12_MAX_CHAIN];
    size_t cert_count;
    const uint8_t *cert_der;
    size_t cert_der_len;

    /* Record sequence numbers at the end of the handshake. Both sides count their own protected
     * records from zero, and the Finished already used one in each direction: a caller that starts a
     * fresh record layer at zero would fail the very first tag check after the handshake. */
    uint64_t client_seq;
    uint64_t server_seq;
} sler_tls12_session;

/* Result codes: 0 success; -1 malformed; -2 verification failed; -3 unsupported parameter;
 * -4 short buffer or transcript overflow. */
int sler_tls12_client_handshake(sler_tls12_io *io,
                                const char *sni,
                                const uint8_t random[32],
                                const uint8_t client_private[32],
                                sler_tls12_session *sess);

/* Finish a handshake whose ClientHello is already on the wire and already in the transcript. The
 * caller passes the exact bytes it sent (handshake message, not the record). */
int sler_tls12_client_handshake_after_hello(sler_tls12_io *io,
                                            const uint8_t *client_hello, size_t client_hello_len,
                                            const char *sni,
                                            const uint8_t random[32],
                                            const uint8_t client_private[32],
                                            sler_tls12_session *sess);

/* Build the TLS 1.2 ClientHello into out (handshake message, type 1). Returns its length, 0 on
 * overflow. Exposed so a client that offers both versions sends exactly one hello. */
size_t sler_tls12_build_client_hello(uint8_t *out, size_t cap, const char *sni,
                                     const uint8_t random[32]);

/* Record layer, exposed so callers can protect application data with the negotiated keys.
 * One rw per direction; sequence numbers start at 0 and belong to the rw, not to the session. */
typedef struct sler_tls12_rw_tag {
    uint8_t key[SLER_TLS12_MAX_KEY];
    uint8_t iv[12];
    size_t key_len;
    int is_chacha;
    uint64_t seq;
} sler_tls12_rw;

void sler_tls12_rw_init(sler_tls12_rw *rw, const sler_tls12_session *sess, int sending);

/* Seal pt into a complete record in out (5-byte header + payload); returns the total length. */
size_t sler_tls12_seal(sler_tls12_rw *rw, uint8_t type,
                       const uint8_t *pt, size_t pt_len, uint8_t *out);

/* Open a complete record; returns 0 and the plaintext length, -1 on a tag failure. */
int sler_tls12_open(sler_tls12_rw *rw, const uint8_t *rec, size_t rec_len,
                    uint8_t *pt, size_t *pt_len);

/* TLS 1.2 PRF: P_SHA256(secret, label || seed) truncated to out_len. Exposed because it is the one
 * piece with published test vectors and no way to observe it from the outside. */
int sler_tls12_prf(const uint8_t *secret, size_t secret_len,
                   const char *label,
                   const uint8_t *seed, size_t seed_len,
                   uint8_t *out, size_t out_len);

/* Same PRF with SHA-384 as the hash, which is what the *_SHA384 suites require (RFC 5289). Choosing
 * SHA-256 for those still produces a self-consistent key schedule -- and every handshake fails with a
 * tag error that reads like a broken cipher. */
int sler_tls12_prf_h(const uint8_t *secret, size_t secret_len,
                     const char *label,
                     const uint8_t *seed, size_t seed_len,
                     uint8_t *out, size_t out_len, int hash384);

/* ------------------------------------------------------------------ memory io, for tests */

typedef struct {
    uint8_t *out;
    size_t out_cap;
    size_t out_len;
    const uint8_t *in;
    size_t in_len;
    size_t in_pos;
} sler_tls12_mem_io;

void sler_tls12_mem_io_init(sler_tls12_io *io, sler_tls12_mem_io *mem);

#ifdef __cplusplus
}
#endif

#endif
