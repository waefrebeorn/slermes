#include "sler_tls13_handshake.h"

#include <string.h>

#include "sler_hash.h"
#include "sler_hkdf.h"
#include "sler_rsa.h"
#include "sler_tls13_clienthello.h"
#include "sler_tls13_keys.h"
#include "sler_tls13_record.h"
#include "sler_tls13_serverhello.h"
#include "sler_x25519.h"
#include "sler_x509.h"

#define TRANSCRIPT_MAX 16384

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

static void tr_hash(const transcript *t, uint8_t out[32]) {
    sler_sha256(t->buf, t->len, out);
}

/* Pull one record out of the caller's stream. Returns 0 on success. */
static int next_record(sler_tls13_in *in, const uint8_t **rec, size_t *rec_len) {
    if (in->pos + 5 > in->len) return -1;
    size_t n = ((size_t)in->data[in->pos + 3] << 8) | in->data[in->pos + 4];
    if (in->pos + 5 + n > in->len) return -1;
    *rec = in->data + in->pos;
    *rec_len = 5 + n;
    in->pos += 5 + n;
    return 0;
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

/* Parse the certificate list in a Certificate message and keep the leaf DER. */
static int leaf_from_certificate(const uint8_t *msg, size_t len, const uint8_t **der, size_t *der_len) {
    if (len < 4 + 4) return -1;
    size_t p = 4;
    size_t ctx_len = msg[p++];
    if (p + ctx_len + 3 > len) return -1;
    p += ctx_len;
    size_t list_len = ((size_t)msg[p] << 16) | ((size_t)msg[p + 1] << 8) | msg[p + 2];
    p += 3;
    if (p + list_len != len) return -1;
    size_t clen = ((size_t)msg[p] << 16) | ((size_t)msg[p + 1] << 8) | msg[p + 2];
    p += 3;
    if (p + clen > len) return -1;
    *der = msg + p;
    *der_len = clen;
    return 0;
}

/* The message a CertificateVerify signs (RFC 8446 4.4.3). */
static void cv_message(const uint8_t transcript_hash[32], uint8_t *out, size_t *out_len) {
    static const char context[] = "TLS 1.3, server CertificateVerify";
    memset(out, 0x20, 64);
    memcpy(out + 64, context, sizeof context);   /* NUL included: it is the separator */
    memcpy(out + 64 + sizeof context, transcript_hash, 32);
    *out_len = 64 + sizeof context + 32;
}

int sler_tls13_client_handshake(sler_tls13_in *in,
                                const char *sni,
                                const uint8_t random[32],
                                const uint8_t client_private[32],
                                uint8_t *client_bytes, size_t cap, size_t *client_len,
                                sler_tls13_session *sess) {
    if (!in || !random || !client_private || !client_bytes || !client_len || !sess) return -1;
    memset(sess, 0, sizeof *sess);
    *client_len = 0;

    static const uint8_t basepoint[32] = {9};
    uint8_t client_public[32];
    sler_x25519(client_public, client_private, basepoint);

    /* 1. ClientHello */
    sler_tls13_clienthello ch;
    memset(&ch, 0, sizeof ch);
    memcpy(ch.random, random, 32);
    memcpy((void *)ch.x25519_public, client_public, 32);
    ch.sni = sni;

    uint8_t ch_msg[512];
    size_t ch_len = 0;
    if (sler_tls13_build_clienthello(&ch, ch_msg, sizeof ch_msg, &ch_len) != 0) return -4;
    if (put_plain_record(client_bytes, cap, client_len, 22, ch_msg, ch_len) != 0) return -4;

    transcript tr;
    memset(&tr, 0, sizeof tr);
    tr_add(&tr, ch_msg, ch_len);

    /* 2. ServerHello */
    const uint8_t *rec;
    size_t rec_len;
    if (next_record(in, &rec, &rec_len) != 0) return -1;
    if (rec[0] != 22) return -1;
    sler_tls13_serverhello sh;
    if (sler_tls13_parse_serverhello(rec + 5, rec_len - 5, &sh) != 0) return -1;
    if (sh.is_hello_retry_request) return -3;        /* not implemented, and not silently ignored */
    if (sh.cipher_suite != 0x1301) return -3;
    if (sh.key_share_group != 0x001d || sh.key_share_len != 32) return -3;
    tr_add(&tr, rec + 5, rec_len - 5);
    sess->cipher_suite = sh.cipher_suite;

    /* 3. key schedule up to the handshake keys */
    uint8_t shared[32];
    sler_x25519(shared, client_private, sh.key_share);
    if (sler_x25519_is_zero(shared)) return -2;

    uint8_t zeros[32] = {0};
    uint8_t early[32], derived[32], hs[32];
    sler_hkdf_extract(early, zeros, 32, zeros, 32);
    /* Derive-Secret over an empty transcript is the hash of the empty string, not 32 zero bytes. */
    {
        uint8_t empty_hash[32];
        sler_sha256("", 0, empty_hash);
        sler_tls13_derive_secret(early, "derived", empty_hash, derived);
    }
    sler_hkdf_extract(hs, derived, 32, shared, 32);

    uint8_t th[32];
    tr_hash(&tr, th);

    uint8_t c_hs[32], s_hs[32];
    sler_tls13_derive_secret(hs, "c hs traffic", th, c_hs);
    sler_tls13_derive_secret(hs, "s hs traffic", th, s_hs);

    uint8_t s_key[16], s_iv[12], c_key[16], c_iv[12];
    if (sler_tls13_traffic_keys(s_hs, 16, 12, s_key, s_iv) != 0) return -1;
    if (sler_tls13_traffic_keys(c_hs, 16, 12, c_key, c_iv) != 0) return -1;

    /* 4. the server's encrypted flight, message by message */
    uint8_t pending[8192];
    size_t pending_len = 0;
    uint64_t seq = 0;
    int got_finished = 0;
    const uint8_t *leaf = NULL;
    size_t leaf_len = 0;

    while (!got_finished) {
        if (next_record(in, &rec, &rec_len) != 0) return -1;

        if (rec[0] == 21) return -2;                 /* alert */

        uint8_t type = 0;
        size_t body_len = 0;
        uint8_t body[8192];
        if (sler_tls13_open_record(s_key, s_iv, seq++, rec, rec_len, &type, body, sizeof body,
                                   &body_len) != 0)
            return -2;
        if (type != 22) return -1;

        if (pending_len + body_len > sizeof pending) return -4;
        memcpy(pending + pending_len, body, body_len);
        pending_len += body_len;

        size_t off = 0;
        while (pending_len - off >= 4) {
            size_t mlen = ((size_t)pending[off + 1] << 16) | ((size_t)pending[off + 2] << 8) |
                          pending[off + 3];
            if (pending_len - off - 4 < mlen) break;   /* wait for the rest */
            const uint8_t *msg = pending + off;
            size_t total = 4 + mlen;
            uint8_t mtype = msg[0];

            if (mtype == 8) {                          /* EncryptedExtensions */
                tr_add(&tr, msg, total);
            } else if (mtype == 11) {                  /* Certificate */
                if (leaf_from_certificate(msg, total, &leaf, &leaf_len) != 0) return -1;
                tr_add(&tr, msg, total);
            } else if (mtype == 15) {                  /* CertificateVerify */
                if (!leaf || leaf_len == 0) return -2;
                if (total < 8) return -1;
                uint16_t alg = (uint16_t)((msg[4] << 8) | msg[5]);
                size_t sig_len = ((size_t)msg[6] << 8) | msg[7];
                if (8 + sig_len != total) return -1;
                if (alg != 0x0804) return -3;          /* only rsa_pss_rsae_sha256 */

                sler_cert cert;
                if (sler_cert_parse(leaf, leaf_len, &cert) != 0) return -1;
                if (!cert.is_rsa || !cert.rsa_n || !cert.rsa_e) return -3;

                uint8_t cv_th[32], cv_msg[160], cv_hash[32];
                size_t cv_len = 0;
                tr_hash(&tr, cv_th);
                cv_message(cv_th, cv_msg, &cv_len);
                sler_sha256(cv_msg, cv_len, cv_hash);
                if (sler_rsa_pss_verify(cert.rsa_n, cert.rsa_n_len, cert.rsa_e, cert.rsa_e_len,
                                        cv_hash, 32, 32, msg + 8, sig_len) != 0)
                    return -2;
                sess->cert_der = leaf;
                sess->cert_der_len = leaf_len;
                tr_add(&tr, msg, total);
            } else if (mtype == 20) {                  /* Finished */
                if (total < 4 + 32) return -1;
                uint8_t fk[32], th2[32], expect[32];
                sler_tls13_finished_key(s_hs, fk);
                tr_hash(&tr, th2);
                sler_hmac_sha256(fk, 32, th2, 32, expect);
                if (memcmp(expect, msg + 4, 32) != 0) return -2;
                tr_add(&tr, msg, total);
                got_finished = 1;
            } else {
                return -1;                              /* unexpected message type */
            }

            off += total;
            if (got_finished) break;
        }

        /* keep whatever was not a complete message */
        if (off) {
            memmove(pending, pending + off, pending_len - off);
            pending_len -= off;
        }
    }

    /* 5. application keys, from the transcript through the server's Finished */
    uint8_t master[32], hs_derived[32], empty_hash[32];
    sler_sha256("", 0, empty_hash);
    sler_tls13_derive_secret(hs, "derived", empty_hash, hs_derived);
    sler_hkdf_extract(master, hs_derived, 32, zeros, 32);

    uint8_t ap_th[32];
    tr_hash(&tr, ap_th);
    sler_tls13_derive_secret(master, "c ap traffic", ap_th, sess->client_app_secret);
    sler_tls13_derive_secret(master, "s ap traffic", ap_th, sess->server_app_secret);
    sler_tls13_derive_secret(master, "exp master", ap_th, sess->exporter_master);
    if (sler_tls13_traffic_keys(sess->server_app_secret, 16, 12, sess->server_key, sess->server_iv) != 0)
        return -1;
    if (sler_tls13_traffic_keys(sess->client_app_secret, 16, 12, sess->client_key, sess->client_iv) != 0)
        return -1;

    /* 6. the client's Finished, in a record sealed with the client handshake keys */
    {
        uint8_t cfk[32], verify[32];
        sler_tls13_finished_key(c_hs, cfk);
        sler_hmac_sha256(cfk, 32, ap_th, 32, verify);

        uint8_t msg[36];
        msg[0] = 20;
        msg[1] = 0;
        msg[2] = 0;
        msg[3] = 32;
        memcpy(msg + 4, verify, 32);

        uint8_t sealed[64];
        size_t sealed_len = 0;
        if (sler_tls13_seal_record(c_key, c_iv, 0, 22, msg, sizeof msg, sealed, sizeof sealed,
                                   &sealed_len) != 0)
            return -4;
        if (*client_len + sealed_len > cap) return -4;
        memcpy(client_bytes + *client_len, sealed, sealed_len);
        *client_len += sealed_len;
    }

    if (tr.overflow) return -4;
    return 0;
}
