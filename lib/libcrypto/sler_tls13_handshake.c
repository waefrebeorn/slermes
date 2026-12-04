#include "sler_tls13_handshake.h"

#include <string.h>

#include "sler_ecc.h"
#include "sler_hash.h"
#include "sler_rsa.h"
#include "sler_tls13_clienthello.h"
#include "sler_tls13_keys.h"
#include "sler_tls13_record.h"
#include "sler_tls13_serverhello.h"
#include "sler_tls13_suite.h"
#include "sler_x25519.h"
#include "sler_x509.h"

#ifdef SLER_TLS_TRACE
#include <stdio.h>
#define TRACE(...) do { fprintf(stderr, __VA_ARGS__); fputc(10, stderr); } while (0)
#else
#define TRACE(...) ((void)0)
#endif

#define TRANSCRIPT_MAX 16384

/* Finished is an HMAC with the suite's hash over the transcript hash. */
static void hmac_suite(const sler_tls13_suite *s, const uint8_t *key, const uint8_t *msg,
                       uint8_t *out) {
    if (s->hash_len == 48) sler_hmac_sha384(key, s->hash_len, msg, s->hash_len, out);
    else sler_hmac_sha256(key, s->hash_len, msg, s->hash_len, out);
}

typedef struct {
    uint8_t buf[TRANSCRIPT_MAX];
    size_t len;
    int overflow;
} transcript;

static void tr_add(transcript *t, const void *p, size_t n) {
    if (t->overflow || t->len + n > sizeof t->buf) {
        t->overflow = 1;
        return;
    }
    memcpy(t->buf + t->len, p, n);
    t->len += n;
}

static void tr_hash(const sler_tls13_suite *s, const transcript *t, uint8_t *out) {
    s->hash(t->buf, t->len, out);
}

/* A plaintext handshake record, as the ClientHello travels in. */
static int put_plain_record(uint8_t *out, size_t cap, size_t *len,
                            uint8_t type, const uint8_t *body, size_t body_len) {
    if (*len + 5 + body_len > cap) return -1;
    out[*len + 0] = type;
    out[*len + 1] = 0x03;
    out[*len + 2] = 0x01;
    out[*len + 3] = (uint8_t)(body_len >> 8);
    out[*len + 4] = (uint8_t)(body_len & 0xff);
    memcpy(out + *len + 5, body, body_len);
    *len += 5 + body_len;
    return 0;
}

/* ------------------------------------------------------------------ memory io */

static int mem_read(void *ctx, uint8_t *buf, size_t cap, size_t *got) {
    sler_tls13_mem_io *m = (sler_tls13_mem_io *)ctx;
    if (m->in_pos + 5 > m->in_len) return -1;
    size_t n = ((size_t)m->in[m->in_pos + 3] << 8) | m->in[m->in_pos + 4];
    if (m->in_pos + 5 + n > m->in_len) return -1;
    if (5 + n > cap) return -1;
    memcpy(buf, m->in + m->in_pos, 5 + n);
    m->in_pos += 5 + n;
    *got = 5 + n;
    return 0;
}

static int mem_write(void *ctx, const uint8_t *buf, size_t len) {
    sler_tls13_mem_io *m = (sler_tls13_mem_io *)ctx;
    if (m->out_len + len > m->out_cap) return -1;
    memcpy(m->out + m->out_len, buf, len);
    m->out_len += len;
    return 0;
}

void sler_tls13_mem_io_init(sler_tls13_io *io, sler_tls13_mem_io *mem) {
    io->read_record = mem_read;
    io->write_all = mem_write;
    io->ctx = mem;
}

/* Walk the certificate list in a Certificate message, copying every entry out.
 *
 * The whole chain matters, not just the leaf: verification is "does this leaf reach a trusted anchor",
 * and the intermediates that make that path are in this message. */
static int certs_from_certificate(const uint8_t *msg, size_t len,
                                  const uint8_t *dsts[], size_t caps[], size_t lens[], size_t *count,
                                  size_t max_certs) {
    if (len < 4 + 4) return -1;
    size_t p = 4;
    size_t ctx_len = msg[p++];
    if (p + ctx_len + 3 > len) return -1;
    p += ctx_len;
    size_t list_len = ((size_t)msg[p] << 16) | ((size_t)msg[p + 1] << 8) | msg[p + 2];
    p += 3;
    if (p + list_len != len) return -1;

    size_t list_end = p + list_len;
    size_t n = 0;
    while (p < list_end) {
        if (p + 3 > list_end) return -1;
        size_t clen = ((size_t)msg[p] << 16) | ((size_t)msg[p + 1] << 8) | msg[p + 2];
        p += 3;
        if (p + clen > list_end) return -1;
        /* Each entry may carry an extension block after the DER; skip it by its own length. */
        size_t entry_end = p + clen;
        if (n < max_certs) {
            if (clen > caps[n]) return -4;
            memcpy((void *)dsts[n], msg + p, clen);
            lens[n] = clen;
            n++;
        }
        p = entry_end;
        if (p + 2 <= list_end) {
            size_t ext_len = ((size_t)msg[p] << 8) | msg[p + 1];
            if (p + 2 + ext_len > list_end) return -1;
            p += 2 + ext_len;
        }
    }
    *count = n;
    return 0;
}

/* The message a CertificateVerify signs (RFC 8446 4.4.3). */
static void cv_message(const uint8_t *transcript_hash, size_t th_len, uint8_t *out, size_t *out_len) {
    static const char context[] = "TLS 1.3, server CertificateVerify";
    memset(out, 0x20, 64);
    memcpy(out + 64, context, sizeof context);   /* the NUL is the separator */
    memcpy(out + 64 + sizeof context, transcript_hash, th_len);
    *out_len = 64 + sizeof context + th_len;
}

int sler_tls13_client_handshake(sler_tls13_io *io,
                                const char *sni,
                                const uint8_t random[32],
                                const uint8_t client_private[32],
                                sler_tls13_session *sess) {
    if (!io || !io->read_record || !io->write_all || !random || !client_private || !sess) return -1;
    memset(sess, 0, sizeof *sess);

    static const uint8_t basepoint[32] = {9};
    uint8_t client_public[32];
    sler_x25519(client_public, client_private, basepoint);

    sler_tls13_clienthello ch;
    memset(&ch, 0, sizeof ch);
    memcpy(ch.random, random, 32);
    memcpy((void *)ch.x25519_public, client_public, 32);
    ch.sni = sni;

    uint8_t ch_msg[512], ch_rec[600];
    size_t ch_len = 0, ch_rec_len = 0;
    if (sler_tls13_build_clienthello(&ch, ch_msg, sizeof ch_msg, &ch_len) != 0) return -4;
    if (put_plain_record(ch_rec, sizeof ch_rec, &ch_rec_len, 22, ch_msg, ch_len) != 0) return -4;
    if (io->write_all(io->ctx, ch_rec, ch_rec_len) != 0) return -1;

    transcript tr;
    memset(&tr, 0, sizeof tr);
    tr_add(&tr, ch_msg, ch_len);

    /* ServerHello */
    uint8_t rec[18432];
    size_t rec_len = 0;
    if (io->read_record(io->ctx, rec, sizeof rec, &rec_len) != 0) return -1;
    if (rec_len < 5) return -1;
    if (rec[0] != 22) {
        TRACE("expected ServerHello, got record type %u (alert level %u description %u)",
              rec[0], rec_len > 5 ? rec[5] : 0, rec_len > 6 ? rec[6] : 0);
        return -1;
    }

    sler_tls13_serverhello sh;
    if (sler_tls13_parse_serverhello(rec + 5, rec_len - 5, &sh) != 0) return -1;
    if (sh.is_hello_retry_request) return -3;
    TRACE("negotiated suite 0x%04x, group 0x%04x", sh.cipher_suite, sh.key_share_group);
    if (sh.key_share_group != 0x001d || sh.key_share_len != 32) return -3;

    const sler_tls13_suite *suite = sler_tls13_suite_for(sh.cipher_suite);
    if (!suite) return -3;
    sess->cipher_suite = sh.cipher_suite;
    sess->hash_len = suite->hash_len;
    sess->key_len = suite->key_len;
    tr_add(&tr, rec + 5, rec_len - 5);

    /* key schedule up to the handshake keys */
    uint8_t shared[32];
    sler_x25519(shared, client_private, sh.key_share);
    if (sler_x25519_is_zero(shared)) return -2;

    uint8_t zeros[SLER_TLS13_MAX_HASH];
    memset(zeros, 0, sizeof zeros);
    uint8_t empty_hash[SLER_TLS13_MAX_HASH];
    suite->hash("", 0, empty_hash);

    uint8_t early[SLER_TLS13_MAX_HASH], derived[SLER_TLS13_MAX_HASH], hs[SLER_TLS13_MAX_HASH];
    suite->extract(early, zeros, suite->hash_len, zeros, suite->hash_len);
    sler_tls13_derive_secret_s(suite, early, "derived", empty_hash, suite->hash_len, derived,
                               suite->hash_len);
    suite->extract(hs, derived, suite->hash_len, shared, 32);

    uint8_t th[SLER_TLS13_MAX_HASH];
    tr_hash(suite, &tr, th);

    uint8_t c_hs[SLER_TLS13_MAX_HASH], s_hs[SLER_TLS13_MAX_HASH];
    sler_tls13_derive_secret_s(suite, hs, "c hs traffic", th, suite->hash_len, c_hs, suite->hash_len);
    sler_tls13_derive_secret_s(suite, hs, "s hs traffic", th, suite->hash_len, s_hs, suite->hash_len);

    uint8_t s_key[SLER_TLS13_MAX_KEY], s_iv[12], c_key[SLER_TLS13_MAX_KEY], c_iv[12];
    if (sler_tls13_traffic_keys_s(suite, s_hs, s_key, s_iv) != 0) return -1;
    if (sler_tls13_traffic_keys_s(suite, c_hs, c_key, c_iv) != 0) return -1;

    /* the server's encrypted flight, message by message */
    uint8_t pending[8192];
    size_t pending_len = 0;
    uint64_t seq = 0;
    int got_finished = 0;
    const uint8_t *leaf = NULL;
    size_t leaf_len = 0;

    while (!got_finished) {
        if (io->read_record(io->ctx, rec, sizeof rec, &rec_len) != 0) return -1;
        if (rec_len < 5) return -1;

        /* Middlebox-compatibility ChangeCipherSpec (RFC 8446 section 5): a plaintext record of type
         * 20 carrying the single byte 0x01, which "MUST simply drop ... without further processing".
         * It is not part of the transcript and does not advance the record sequence number. */
        if (rec[0] == 0x14 && rec_len == 6 && rec[5] == 0x01) continue;

        if (rec[0] == 21) {
            TRACE("alert: level %u description %u", rec_len > 5 ? rec[5] : 0,
                  rec_len > 6 ? rec[6] : 0);
            return -2;
        }

        uint8_t type = 0;
        size_t body_len = 0;
        uint8_t body[8192];
        if (sler_tls13_open_record_k(sh.cipher_suite, s_key, s_iv, seq++, rec, rec_len, &type, body,
                                     sizeof body, &body_len) != 0)
            return -2;
        if (type != 22) return -1;

        if (pending_len + body_len > sizeof pending) return -4;
        memcpy(pending + pending_len, body, body_len);
        pending_len += body_len;

        size_t off = 0;
        while (pending_len - off >= 4) {
            size_t mlen = ((size_t)pending[off + 1] << 16) | ((size_t)pending[off + 2] << 8) |
                          pending[off + 3];
            if (pending_len - off - 4 < mlen) break;
            const uint8_t *msg = pending + off;
            size_t total = 4 + mlen;
            uint8_t mtype = msg[0];

            if (mtype == 8) {
                tr_add(&tr, msg, total);
            } else if (mtype == 11) {
                const uint8_t *dsts[SLER_TLS13_MAX_CHAIN];
                size_t caps[SLER_TLS13_MAX_CHAIN];
                for (size_t i = 0; i < SLER_TLS13_MAX_CHAIN; i++) {
                    dsts[i] = sess->cert_store[i];
                    caps[i] = sizeof sess->cert_store[i];
                }
                if (certs_from_certificate(msg, total, dsts, caps, sess->cert_lens, &sess->cert_count,
                                           SLER_TLS13_MAX_CHAIN) != 0)
                    return -1;
                if (sess->cert_count == 0) return -1;
                for (size_t i = 0; i < sess->cert_count; i++)
                    sess->certs[i] = sess->cert_store[i];
                sess->cert_der = sess->certs[0];
                sess->cert_der_len = sess->cert_lens[0];
                leaf = sess->cert_der;
                leaf_len = sess->cert_der_len;
                tr_add(&tr, msg, total);
            } else if (mtype == 15) {
                if (!leaf || leaf_len == 0) return -2;
                if (total < 8) return -1;
                uint16_t alg = (uint16_t)((msg[4] << 8) | msg[5]);
                size_t sig_len = ((size_t)msg[6] << 8) | msg[7];
                if (8 + sig_len != total) return -1;

                uint8_t cv_th[SLER_TLS13_MAX_HASH], cv_msg[192], cv_hash[64];
                size_t cv_len = 0, cv_hash_len = 0;
                tr_hash(suite, &tr, cv_th);
                cv_message(cv_th, suite->hash_len, cv_msg, &cv_len);

                sler_cert cert;
                if (sler_cert_parse(leaf, leaf_len, &cert) != 0) return -1;

                if (alg == 0x0804) {
                    if (!cert.is_rsa || !cert.rsa_n || !cert.rsa_e) return -3;
                    sler_sha256(cv_msg, cv_len, cv_hash);
                    cv_hash_len = 32;
                    if (sler_rsa_pss_verify(cert.rsa_n, cert.rsa_n_len, cert.rsa_e, cert.rsa_e_len,
                                            cv_hash, 32, 32, msg + 8, sig_len) != 0)
                        return -2;
                } else if (alg == 0x0403 || alg == 0x0503 || alg == 0x0603) {
                    if (!cert.is_ec || !cert.ec_point) return -3;
                    sler_ec_curve curve = sler_ec_curve_from_oid(cert.ec_curve_oid);
                    if (curve == SLER_EC_UNKNOWN) return -3;
                    if (alg == 0x0503) { sler_sha384(cv_msg, cv_len, cv_hash); cv_hash_len = 48; }
                    else if (alg == 0x0603) { sler_sha512(cv_msg, cv_len, cv_hash); cv_hash_len = 64; }
                    else { sler_sha256(cv_msg, cv_len, cv_hash); cv_hash_len = 32; }
                    if (sler_ecdsa_verify_point(curve, cert.ec_point, cert.ec_point_len, cv_hash,
                                                cv_hash_len, msg + 8, sig_len) != 1)
                        return -2;
                } else {
                    TRACE("unsupported CertificateVerify algorithm 0x%04x", alg);
                    return -3;
                }
                (void)cv_hash_len;
                tr_add(&tr, msg, total);
            } else if (mtype == 20) {
                if (mlen < 32) return -1;
                uint8_t fk[SLER_TLS13_MAX_HASH], th2[SLER_TLS13_MAX_HASH], expect[SLER_TLS13_MAX_HASH];
                sler_tls13_expand_label_s(suite, s_hs, "finished", NULL, 0, fk, suite->hash_len);
                tr_hash(suite, &tr, th2);
                hmac_suite(suite, fk, th2, expect);
                if (memcmp(expect, msg + 4, suite->hash_len) != 0) return -2;
                tr_add(&tr, msg, total);
                got_finished = 1;
            } else {
                TRACE("unexpected handshake message type %u", mtype);
                return -1;
            }

            off += total;
            if (got_finished) break;
        }

        if (off) {
            memmove(pending, pending + off, pending_len - off);
            pending_len -= off;
        }
    }

    /* application keys, from the transcript through the server's Finished */
    uint8_t master[SLER_TLS13_MAX_HASH], hs_derived[SLER_TLS13_MAX_HASH];
    sler_tls13_derive_secret_s(suite, hs, "derived", empty_hash, suite->hash_len, hs_derived,
                               suite->hash_len);
    suite->extract(master, hs_derived, suite->hash_len, zeros, suite->hash_len);

    uint8_t ap_th[SLER_TLS13_MAX_HASH];
    tr_hash(suite, &tr, ap_th);
    sler_tls13_derive_secret_s(suite, master, "c ap traffic", ap_th, suite->hash_len,
                               sess->client_app_secret, suite->hash_len);
    sler_tls13_derive_secret_s(suite, master, "s ap traffic", ap_th, suite->hash_len,
                               sess->server_app_secret, suite->hash_len);
    sler_tls13_derive_secret_s(suite, master, "exp master", ap_th, suite->hash_len,
                               sess->exporter_master, suite->hash_len);
    if (sler_tls13_traffic_keys_s(suite, sess->server_app_secret, sess->server_key, sess->server_iv) != 0)
        return -1;
    if (sler_tls13_traffic_keys_s(suite, sess->client_app_secret, sess->client_key, sess->client_iv) != 0)
        return -1;

    /* the client's Finished, sealed with the client handshake keys */
    {
        uint8_t cfk[SLER_TLS13_MAX_HASH], verify[SLER_TLS13_MAX_HASH];
        sler_tls13_expand_label_s(suite, c_hs, "finished", NULL, 0, cfk, suite->hash_len);
        hmac_suite(suite, cfk, ap_th, verify);

        uint8_t msg[4 + SLER_TLS13_MAX_HASH];
        msg[0] = 20;
        msg[1] = 0;
        msg[2] = 0;
        msg[3] = (uint8_t)suite->hash_len;
        memcpy(msg + 4, verify, suite->hash_len);

        uint8_t sealed[128];
        size_t sealed_len = 0;
        if (sler_tls13_seal_record_k(sh.cipher_suite, c_key, c_iv, 0, 22, msg, 4 + suite->hash_len,
                                     sealed, sizeof sealed, &sealed_len) != 0)
            return -4;
        if (io->write_all(io->ctx, sealed, sealed_len) != 0) return -1;
    }

    if (tr.overflow) return -4;
    return 0;
}
