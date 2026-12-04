#ifndef SLER_TLS13_RECORD_H
#define SLER_TLS13_RECORD_H

/* TLS 1.3 record protection (RFC 8446 section 5).
 *
 * After the ServerHello every record is an AEAD-sealed blob whose outer content type is
 * application_data: the real content type is appended to the plaintext and sealed with it, so an
 * observer cannot tell a handshake message from application data. The AEAD's additional data is the
 * five-byte record header, which is why a header cannot be edited in flight, and the nonce is the
 * static IV xored with the 64-bit sequence number, which is why a record cannot be replayed or
 * reordered without the tag failing.
 *
 * The _k entry points take the negotiated cipher suite, because the AEAD and key length depend on it:
 * AES-128-GCM, AES-256-GCM or ChaCha20-Poly1305. The older 16-byte-key entry points remain as
 * TLS_AES_128_GCM_SHA256 shortcuts.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* nonce = iv with the low 8 bytes xored with the sequence number */
void sler_tls13_nonce(const uint8_t iv[12], uint64_t seq, uint8_t nonce[12]);

int sler_tls13_seal_record_k(uint16_t suite, const uint8_t *key, const uint8_t *iv, uint64_t seq,
                             uint8_t content_type, const uint8_t *plain, size_t len,
                             uint8_t *out, size_t cap, size_t *out_len);

int sler_tls13_open_record_k(uint16_t suite, const uint8_t *key, const uint8_t *iv, uint64_t seq,
                             const uint8_t *rec, size_t rec_len,
                             uint8_t *content_type, uint8_t *plain, size_t cap, size_t *plain_len);

int sler_tls13_seal_record(const uint8_t key[16], const uint8_t iv[12], uint64_t seq,
                           uint8_t content_type, const uint8_t *plain, size_t len,
                           uint8_t *out, size_t cap, size_t *out_len);

int sler_tls13_open_record(const uint8_t key[16], const uint8_t iv[12], uint64_t seq,
                           const uint8_t *rec, size_t rec_len,
                           uint8_t *content_type, uint8_t *plain, size_t cap, size_t *plain_len);

#ifdef __cplusplus
}
#endif

#endif
