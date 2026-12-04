/* TLS 1.2 ECDHE client handshake (RFC 5246, RFC 8422, RFC 7905).
 *
 * Written against the RFC text rather than against a working client, and driven through an io interface
 * so the same code can be replayed against recorded bytes and run over Winsock unchanged.
 *
 * The parts that go wrong quietly, and what is done about them here:
 *
 *   The transcript is every handshake message, exactly as sent, in order -- including the ones the
 *   client sends. A Finished that hashes the wrong set of messages still "works" against a server that
 *   is equally confused and fails against every real one.
 *
 *   The ServerKeyExchange signature covers client_random || server_random || params. Getting that
 *   ordering wrong produces a signature that verifies for nobody, and the tempting fix -- skip the
 *   check -- is exactly the bug this file exists to prevent.
 *
 *   Record sequence numbers are per direction and start at 0 for the first protected record; the AAD
 *   binds them, so an off-by-one shows up as a tag failure rather than as silent corruption.
 */

#include "sler_tls12.h"

#include "sler_aes.h"
#include "sler_chacha.h"
#include "sler_ecc.h"
#include "sler_hash.h"
#include "sler_rsa.h"
#include "sler_x25519.h"
#include "sler_x509.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SLER_TLS_TRACE
#define TRACE(...) fprintf(stderr, "[tls12] " __VA_ARGS__), fputc('\n', stderr)
#else
#define TRACE(...) ((void)0)
#endif

#define REC_MAX 18432
#define TR_MAX 16384


/* Every refusal names its line: a bare -1 from a 700-line state machine tells the person debugging it
 * nothing, and the first real handshake failed exactly that way. */
static int fail_at(int line, int rc) {
    TRACE("refused at line %d with %d", line, rc);
    return rc;
}

/* ------------------------------------------------------------------ small writers */

static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static unsigned get16(const uint8_t *p) { return ((unsigned)p[0] << 8) | p[1]; }

/* ------------------------------------------------------------------ transcript */

typedef struct {
    uint8_t buf[TR_MAX];
    size_t len;
    int overflow;
} tr_t;

static void tr_add(tr_t *t, const uint8_t *msg, size_t len) {
    if (t->overflow) return;
    if (t->len + len > sizeof t->buf) { t->overflow = 1; return; }
    memcpy(t->buf + t->len, msg, len);
    t->len += len;
}

static int g_hash384;   /* set once the suite is known; the transcript hash follows it */

static void tr_hash(const tr_t *t, uint8_t out[64]) {
    if (g_hash384) sler_sha384(t->buf, t->len, out);
    else sler_sha256(t->buf, t->len, out);
}

/* ------------------------------------------------------------------ record crypto */

void sler_tls12_rw_init(sler_tls12_rw *rw, const sler_tls12_session *sess, int sending) {
    memset(rw, 0, sizeof *rw);
    memcpy(rw->key, sending ? sess->client_key : sess->server_key, sess->key_len);
    memcpy(rw->iv, sending ? sess->client_iv : sess->server_iv, 12);
    rw->key_len = sess->key_len;
    rw->is_chacha = sess->is_chacha;
    rw->seq = sending ? sess->client_seq : sess->server_seq;
}

static void build_aad(uint8_t aad[13], uint64_t seq, uint8_t type, size_t plain_len) {
    for (int i = 0; i < 8; i++) aad[i] = (uint8_t)(seq >> (56 - 8 * i));
    aad[8] = type;
    aad[9] = 0x03;
    aad[10] = 0x03;
    put16(aad + 11, (unsigned)plain_len);
}

static void build_nonce(const sler_tls12_rw *w, uint64_t seq, uint8_t nonce[12]) {
    /* RFC 7905 section 2 for ChaCha and RFC 5288 for GCM share this shape: the 64-bit sequence
     * number, right-aligned and left-padded with zeros, XORed into the write IV. */
    uint8_t pad[12];
    memset(pad, 0, 4);
    for (int i = 0; i < 8; i++) pad[4 + i] = (uint8_t)(seq >> (56 - 8 * i));
    for (int i = 0; i < 12; i++) nonce[i] = (uint8_t)(w->iv[i] ^ pad[i]);
}

/* Seal one record: writes 5-byte header + payload into out; returns the total length. */
size_t sler_tls12_seal(sler_tls12_rw *w, uint8_t type, const uint8_t *pt, size_t pt_len, uint8_t *out) {
    uint8_t aad[13], nonce[12], tag[16];
    build_aad(aad, w->seq, type, pt_len);
    build_nonce(w, w->seq, nonce);

    out[0] = type;
    out[1] = 0x03;
    out[2] = 0x03;

    size_t body;
    if (w->is_chacha) {
        sler_chacha20_poly1305_seal(w->key, nonce, aad, sizeof aad, pt, pt_len, out + 5, tag);
        memcpy(out + 5 + pt_len, tag, 16);
        body = pt_len + 16;
    } else {
        sler_aes a;
        sler_aes_init(&a, w->key, w->key_len);
        /* AES-GCM in TLS 1.2 carries an 8-byte explicit nonce, which is the sequence number. */
        memcpy(out + 5, nonce + 4, 8);
        sler_aes_gcm_encrypt(&a, nonce, aad, sizeof aad, pt, pt_len, out + 13, tag);
        memcpy(out + 13 + pt_len, tag, 16);
        body = 8 + pt_len + 16;
    }
    put16(out + 3, (unsigned)body);
    w->seq++;
    return 5 + body;
}

/* Open one record; header already validated. Returns 0 on success, -1 on tag failure. */
int sler_tls12_open(sler_tls12_rw *r, const uint8_t *rec, size_t rec_len, uint8_t *pt, size_t *pt_len) {
    uint8_t type = rec[0];
    size_t body = rec_len - 5;
    uint8_t aad[13], nonce[12], tag[16];

    if (r->is_chacha) {
        if (body < 16) return -1;
        size_t ct_len = body - 16;
        build_aad(aad, r->seq, type, ct_len);
        build_nonce(r, r->seq, nonce);
        memcpy(tag, rec + 5 + ct_len, 16);
        if (sler_chacha20_poly1305_open(r->key, nonce, aad, sizeof aad, rec + 5, ct_len, pt, tag) != 0)
            return -1;
        *pt_len = ct_len;
    } else {
        if (body < 8 + 16) return -1;
        size_t ct_len = body - 8 - 16;
        build_aad(aad, r->seq, type, ct_len);
        uint8_t full_nonce[12];
        memcpy(full_nonce, r->iv, 4);
        memcpy(full_nonce + 4, rec + 5, 8);
        memcpy(tag, rec + 5 + 8 + ct_len, 16);
        sler_aes a;
        sler_aes_init(&a, r->key, r->key_len);
        if (sler_aes_gcm_decrypt(&a, full_nonce, aad, sizeof aad, rec + 13, ct_len, tag, pt) != 0)
            return -1;
        (void)nonce;
        *pt_len = ct_len;
    }
    r->seq++;
    return 0;
}

/* ------------------------------------------------------------------ suites */

typedef struct {
    uint16_t id;
    int is_chacha;
    size_t key_len;
    int needs_ecdsa_cert;   /* 1 = ECDHE-ECDSA, 0 = ECDHE-RSA */
    int hash384;            /* AES-256-GCM suites are *_SHA384: PRF and Finished hash are SHA-384 */
} suite_t;

static const suite_t k_suites[] = {
    { 0xCCA9, 1, 32, 1, 0 },   /* ECDHE-ECDSA-CHACHA20-POLY1305 */
    { 0xCCA8, 1, 32, 0, 0 },   /* ECDHE-RSA-CHACHA20-POLY1305   */
    { 0xC02B, 0, 16, 1, 0 },   /* ECDHE-ECDSA-AES128-GCM-SHA256 */
    { 0xC02F, 0, 16, 0, 0 },   /* ECDHE-RSA-AES128-GCM-SHA256   */
    { 0xC02C, 0, 32, 1, 1 },   /* ECDHE-ECDSA-AES256-GCM-SHA384 */
    { 0xC030, 0, 32, 0, 1 },   /* ECDHE-RSA-AES256-GCM-SHA384   */
};

static const suite_t *suite_find(uint16_t id) {
    for (size_t i = 0; i < sizeof k_suites / sizeof k_suites[0]; i++)
        if (k_suites[i].id == id) return &k_suites[i];
    return NULL;
}

/* ------------------------------------------------------------------ ClientHello */

/* RFC 8422 section 5.1.1: x25519 (0x001D) and secp256r1 (0x0017) in preference order. */
size_t sler_tls12_build_client_hello(uint8_t *out, size_t cap, const char *sni,
                                     const uint8_t random[32]) {
    if (!out || cap < 512) return 0;
    uint8_t ext[512];
    size_t e = 0;

    /* server_name (0) */
    size_t sni_len = strlen(sni);
    put16(ext + e, 0x0000); put16(ext + e + 2, (unsigned)(5 + sni_len)); e += 4;
    put16(ext + e, (unsigned)(3 + sni_len)); e += 2;
    ext[e++] = 0x00;                       /* host_name */
    put16(ext + e, (unsigned)sni_len); e += 2;
    memcpy(ext + e, sni, sni_len); e += sni_len;

    /* renegotiation_info (0xff01), empty */
    put16(ext + e, 0xff01); put16(ext + e + 2, 1); e += 4; ext[e++] = 0x00;

    /* extended_master_secret (0x0017), RFC 7627 */
    put16(ext + e, 0x0017); put16(ext + e + 2, 0); e += 4;

    /* supported_groups (0x000a): x25519, secp256r1 */
    put16(ext + e, 0x000a); put16(ext + e + 2, 6); e += 4;
    put16(ext + e, 4); put16(ext + e + 2, 0x001d); put16(ext + e + 4, 0x0017); e += 6;

    /* ec_point_formats (0x000b): uncompressed only */
    put16(ext + e, 0x000b); put16(ext + e + 2, 2); e += 4;
    ext[e++] = 1; ext[e++] = 0;

    /* signature_algorithms (0x000d) */
    {
        static const uint16_t algs[] = {
            0x0403,  /* ecdsa_secp256r1_sha256 */
            0x0503,  /* ecdsa_secp384r1_sha384 */
            0x0804,  /* rsa_pss_rsae_sha256    */
            0x0401,  /* rsa_pkcs1_sha256       */
        };
        size_t n = sizeof algs / sizeof algs[0];
        put16(ext + e, 0x000d); put16(ext + e + 2, (unsigned)(2 + 2 * n)); e += 4;
        put16(ext + e, (unsigned)(2 * n)); e += 2;
        for (size_t i = 0; i < n; i++) { put16(ext + e, algs[i]); e += 2; }
    }

    /* ALPN (0x0010): http/1.1 only. Advertising "h2" and then speaking HTTP/1.1 is how you get a
     * binary SETTINGS frame back where a status line should be -- measured against
     * registry.npmjs.org, which took the h2 offer. The HTTP layer in this tree is HTTP/1.1, so it
     * must not claim otherwise. */
    {
        static const char a1[] = "http/1.1";
        size_t list = 1 + sizeof a1 - 1;
        put16(ext + e, 0x0010); put16(ext + e + 2, (unsigned)(2 + list)); e += 4;
        put16(ext + e, (unsigned)list); e += 2;
        ext[e++] = (uint8_t)(sizeof a1 - 1); memcpy(ext + e, a1, sizeof a1 - 1); e += sizeof a1 - 1;
    }

    /* session_ticket (0x0023), empty: we never resume, but a zero-length offer keeps the option open */
    put16(ext + e, 0x0023); put16(ext + e + 2, 0); e += 4;

    /* Handshake wrapper */
    size_t p = 4;
    out[p++] = 0x03; out[p++] = 0x03;      /* client_version TLS 1.2 */
    memcpy(out + p, random, 32); p += 32;
    out[p++] = 0;                          /* session_id length 0 */

    size_t suites = sizeof k_suites / sizeof k_suites[0];
    put16(out + p, (unsigned)(2 * suites)); p += 2;
    for (size_t i = 0; i < suites; i++) { put16(out + p, k_suites[i].id); p += 2; }

    out[p++] = 1; out[p++] = 0;            /* compression: null only */

    put16(out + p, (unsigned)e); p += 2;
    memcpy(out + p, ext, e); p += e;

    out[0] = 1;                            /* handshake type: client_hello */
    out[1] = (uint8_t)((p - 4) >> 16);
    out[2] = (uint8_t)((p - 4) >> 8);
    out[3] = (uint8_t)(p - 4);
    return p;
}

/* ------------------------------------------------------------------ handshake */

static int sler_tls12_handshake_core(sler_tls12_io *io,
                                     const char *sni,
                                     const uint8_t random[32],
                                     const uint8_t client_private[32],
                                     sler_tls12_session *sess,
                                     const uint8_t *precomputed_hello, size_t precomputed_len,
                                     int send_hello) {
    if (!io || !io->read_record || !io->write_all || !sni || !random || !client_private || !sess)
        return fail_at(__LINE__, -1);
    memset(sess, 0, sizeof *sess);

    g_hash384 = 0;   /* until the suite says otherwise */
    tr_t tr;
    memset(&tr, 0, sizeof tr);

    uint8_t msg[REC_MAX];
    uint8_t rec[REC_MAX];
    size_t rec_len = 0;

    /* ---- ClientHello
     * The caller can supply the hello instead of having it built here: a client that offers TLS 1.3
     * first needs the *same* hello to cover the 1.2 suites too, and only knows which version it got
     * after the ServerHello arrives. In that case the hello was already sent and already hashed. */
    size_t hello_len = 0;
    if (precomputed_hello) {
        hello_len = precomputed_len;
        if (hello_len > sizeof msg || hello_len < 4) return fail_at(__LINE__, -4);
        memcpy(msg, precomputed_hello, hello_len);
    } else {
        hello_len = sler_tls12_build_client_hello(msg, sizeof msg, sni, random);
    }
    if (send_hello) {
        uint8_t flight[REC_MAX];
        flight[0] = 22; flight[1] = 0x03; flight[2] = 0x01;
        put16(flight + 3, (unsigned)hello_len);
        memcpy(flight + 5, msg, hello_len);
        if (io->write_all(io->ctx, flight, 5 + hello_len) != 0) return fail_at(__LINE__, -1);
    }
    tr_add(&tr, msg, hello_len);

    /* ---- ServerHello, until ServerHelloDone (certificate and key exchange arrive in between) */
    uint8_t server_random[32];
    int have_sh = 0, have_cert = 0, have_ske = 0, have_done = 0, ems = 0;
    uint8_t server_pub[32];
    size_t server_pub_len = 0;
    uint16_t sig_alg = 0;

    while (!have_done) {
        rec_len = 0;
        if (io->read_record(io->ctx, rec, sizeof rec, &rec_len) != 0) return fail_at(__LINE__, -1);
        if (rec_len < 5) return fail_at(__LINE__, -1);
        uint8_t rtype = rec[0];
        const uint8_t *body = rec + 5;
        size_t blen = rec_len - 5;

        if (rtype == 21) {                      /* alert: report, do not ignore */
            TRACE("alert level %u description %u", blen > 1 ? body[0] : 0, blen > 1 ? body[1] : 0);
            return fail_at(__LINE__, -2);
        }
        if (rtype != 22) { TRACE("unexpected record type %u", rtype); return fail_at(__LINE__, -1); }

        size_t off = 0;
        while (off + 4 <= blen) {
            uint8_t mtype = body[off];
            size_t mlen = ((size_t)body[off + 1] << 16) | ((size_t)body[off + 2] << 8) | body[off + 3];
            if (off + 4 + mlen > blen) return fail_at(__LINE__, -1);
            const uint8_t *p = body + off + 4;
            size_t total = 4 + mlen;

            switch (mtype) {
            case 2: {   /* server_hello */
                if (mlen < 38) return fail_at(__LINE__, -1);
                if (p[0] != 0x03 || p[1] != 0x03) { TRACE("server version %u.%u", p[0], p[1]); return fail_at(__LINE__, -3); }
                memcpy(server_random, p + 2, 32);
                size_t sid_len = p[34];
                size_t q = 35 + sid_len;
                if (q + 3 > mlen) return fail_at(__LINE__, -1);
                uint16_t suite = (uint16_t)get16(p + q);
                q += 2;
                if (p[q] != 0) return fail_at(__LINE__, -3);              /* compression must be null */
                q++;
                if (suite_find(suite) == NULL) { TRACE("suite 0x%04x refused", suite); return fail_at(__LINE__, -3); }
                sess->suite = suite;
                sess->is_chacha = suite_find(suite)->is_chacha;
                sess->key_len = suite_find(suite)->key_len;
                sess->hash384 = suite_find(suite)->hash384;
                g_hash384 = sess->hash384;

                /* extensions */
                if (q + 2 <= mlen) {
                    size_t elen = get16(p + q);
                    q += 2;
                    size_t eend = q + elen;
                    if (eend > mlen) return fail_at(__LINE__, -1);
                    while (q + 4 <= eend) {
                        uint16_t et = (uint16_t)get16(p + q);
                        size_t sz = get16(p + q + 2);
                        q += 4;
                        if (q + sz > eend) return fail_at(__LINE__, -1);
                        if (et == 0x0017) ems = 1;   /* server accepted extended_master_secret */
                        if (et == 0x0023) { TRACE("session ticket offered by server; resumption unsupported"); }
                        q += sz;
                    }
                }
                have_sh = 1;
                break;
            }
            case 11: {  /* certificate */
                size_t q = 0;
                if (mlen < 3) return fail_at(__LINE__, -1);
                size_t list = ((size_t)p[0] << 16) | ((size_t)p[1] << 8) | p[2];
                q = 3;
                if (q + list > mlen) return fail_at(__LINE__, -1);
                size_t end = q + list;
                sess->cert_count = 0;
                while (q + 3 <= end && sess->cert_count < SLER_TLS12_MAX_CHAIN) {
                    size_t clen = ((size_t)p[q] << 16) | ((size_t)p[q + 1] << 8) | p[q + 2];
                    q += 3;
                    if (q + clen > end) return fail_at(__LINE__, -1);
                    if (clen > SLER_TLS12_CERT_MAX) return fail_at(__LINE__, -4);
                    memcpy(sess->cert_store[sess->cert_count], p + q, clen);
                    sess->certs[sess->cert_count] = sess->cert_store[sess->cert_count];
                    sess->cert_lens[sess->cert_count] = clen;
                    sess->cert_count++;
                    q += clen;
                }
                if (sess->cert_count == 0) return fail_at(__LINE__, -1);
                sess->cert_der = sess->certs[0];
                sess->cert_der_len = sess->cert_lens[0];
                have_cert = 1;
                break;
            }
            case 12: {  /* server_key_exchange */
                if (mlen < 4) return fail_at(__LINE__, -1);
                if (p[0] != 3) { TRACE("curve_type %u (only named_curve)", p[0]); return fail_at(__LINE__, -3); }
                uint16_t curve = (uint16_t)get16(p + 1);
                if (curve != 0x001d) { TRACE("curve 0x%04x (only x25519)", curve); return fail_at(__LINE__, -3); }
                /* RFC 8422 5.4: ServerECDHParams carries "ECPoint public" as opaque point <1..2^8-1>,
                 * so the point is length-prefixed here -- unlike a TLS 1.3 KeyShareEntry, where the
                 * length lives in the extension. Reading it as a bare 32 bytes put the signature
                 * algorithm one byte early (0x6608 instead of 0x0401) and produced a refusal that
                 * looked like a broken server. */
                size_t plen = p[3];
                if (plen != 32) { TRACE("point length %zu", plen); return fail_at(__LINE__, -3); }
                if (mlen < 4 + plen + 4) return fail_at(__LINE__, -1);
                memcpy(server_pub, p + 4, 32);
                server_pub_len = 32;

                /* signature over client_random || server_random || params (RFC 4492 5.4) */
                size_t q = 4 + plen;
                sig_alg = (uint16_t)get16(p + q);
                size_t sig_len = get16(p + q + 2);
                q += 4;
                TRACE("SKE mlen=%zu sig_alg=0x%04x sig_len=%zu -> %zu", mlen, sig_alg, sig_len, q + sig_len);
                if (q + sig_len != mlen) return fail_at(__LINE__, -1);

                if (!have_cert) return fail_at(__LINE__, -1);
                sler_cert cert;
                if (sler_cert_parse(sess->cert_der, sess->cert_der_len, &cert) != 0) return fail_at(__LINE__, -1);

                uint8_t signed_msg[32 + 32 + 4 + 32 + 4], h[64];
                size_t sp = 0;
                memcpy(signed_msg + sp, random, 32); sp += 32;
                memcpy(signed_msg + sp, server_random, 32); sp += 32;
                /* The signed bytes are client_random || server_random || ServerECDHParams, and the
                 * params include the point length byte: 36 bytes for x25519, not 35. One byte short and
                 * the signature is over a message no peer ever signed. */
                memcpy(signed_msg + sp, p, 4 + plen); sp += 4 + plen;
                (void)server_pub_len;

                int ok = 0;
                if (sig_alg == 0x0403) {
                    if (!cert.is_ec || !cert.ec_point) return fail_at(__LINE__, -3);
                    sler_ec_curve curve_c = sler_ec_curve_from_oid(cert.ec_curve_oid);
                    if (curve_c == SLER_EC_UNKNOWN) return fail_at(__LINE__, -3);
                    sler_sha256(signed_msg, sp, h);
                    ok = sler_ecdsa_verify_point(curve_c, cert.ec_point, cert.ec_point_len,
                                                 h, 32, p + q, sig_len) == 1;
                } else if (sig_alg == 0x0503) {
                    if (!cert.is_ec || !cert.ec_point) return fail_at(__LINE__, -3);
                    sler_ec_curve curve_c = sler_ec_curve_from_oid(cert.ec_curve_oid);
                    if (curve_c == SLER_EC_UNKNOWN) return fail_at(__LINE__, -3);
                    sler_sha384(signed_msg, sp, h);
                    ok = sler_ecdsa_verify_point(curve_c, cert.ec_point, cert.ec_point_len,
                                                 h, 48, p + q, sig_len) == 1;
                } else if (sig_alg == 0x0804) {
                    if (!cert.is_rsa || !cert.rsa_n || !cert.rsa_e) return fail_at(__LINE__, -3);
                    sler_sha256(signed_msg, sp, h);
                    ok = sler_rsa_pss_verify(cert.rsa_n, cert.rsa_n_len, cert.rsa_e, cert.rsa_e_len,
                                             h, 32, 32, p + q, sig_len) == 0;
                } else if (sig_alg == 0x0401) {
                    static const uint8_t sha256_di[] = {
                        0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60, 0x86, 0x48, 0x01, 0x65,
                        0x03, 0x04, 0x02, 0x01, 0x05, 0x00, 0x04, 0x20 };
                    if (!cert.is_rsa || !cert.rsa_n || !cert.rsa_e) return fail_at(__LINE__, -3);
                    sler_sha256(signed_msg, sp, h);
                    ok = sler_rsa_verify_pkcs1(cert.rsa_n, cert.rsa_n_len, cert.rsa_e, cert.rsa_e_len,
                                               h, 32, sha256_di, sizeof sha256_di,
                                               p + q, sig_len) == 0;
                } else {
                    TRACE("signature algorithm 0x%04x unsupported", sig_alg);
                    return fail_at(__LINE__, -3);
                }
                if (!ok) { TRACE("server key exchange signature INVALID"); return fail_at(__LINE__, -2); }
                have_ske = 1;
                break;
            }
            case 14:    /* server_hello_done */
                have_done = 1;
                break;
            case 4:     /* new_session_ticket: kept in the transcript, not acted on */
                break;
            default:
                TRACE("unexpected handshake type %u", mtype);
                return fail_at(__LINE__, -1);
            }

            /* Everything the peer sends before its ChangeCipherSpec is in the handshake hash --
             * including a NewSessionTicket, which OpenSSL servers send between ServerHelloDone and
             * CCS. Leaving it out made both a local s_server and registry.npmjs.org compute a
             * different "server finished" than we did, while the record tags still matched: the keys
             * were right and only the transcript was short. */
            tr_add(&tr, body + off, total);
            off += total;
        }
    }

    if (!have_sh || !have_cert || !have_ske) {
        TRACE("missing handshake part: sh=%d cert=%d ske=%d", have_sh, have_cert, have_ske);
        return fail_at(__LINE__, -1);
    }

    /* ---- pre-master secret from x25519 */
    static const uint8_t basepoint[32] = { 9 };
    uint8_t pre_master[32], client_pub[32];
    sler_x25519(client_pub, client_private, basepoint);
    sler_x25519(pre_master, client_private, server_pub);
    if (sler_x25519_is_zero(pre_master)) return fail_at(__LINE__, -2);   /* small-order point: RFC 7748 6.1 */

    /* ---- master secret */
    uint8_t seed[64];
    memcpy(seed, random, 32);
    memcpy(seed + 32, server_random, 32);
    if (ems) {
        /* RFC 7627: session_hash covers every handshake message up to and including
         * ClientKeyExchange, so the transcript is hashed after it is appended below. */
        TRACE("extended_master_secret negotiated");
    } else {
        if (sler_tls12_prf_h(pre_master, sizeof pre_master, "master secret", seed, sizeof seed,
                             sess->master, 48, g_hash384) != 0) return fail_at(__LINE__, -1);
    }

    /* ---- ClientKeyExchange */
    size_t cke_len = 0;
    msg[cke_len++] = 16;
    msg[cke_len++] = 0; msg[cke_len++] = 0; msg[cke_len++] = 33;
    msg[cke_len++] = 32;
    memcpy(msg + cke_len, client_pub, 32);
    cke_len += 32;
    tr_add(&tr, msg, cke_len);

    if (ems) {
        uint8_t session_hash[64];
        tr_hash(&tr, session_hash);
        if (sler_tls12_prf_h(pre_master, sizeof pre_master, "extended master secret",
                             session_hash, g_hash384 ? 48u : 32u, sess->master, 48,
                             g_hash384) != 0) return fail_at(__LINE__, -1);
    }

    /* ---- key block */
    uint8_t key_seed[64], block[128];
    memcpy(key_seed, server_random, 32);
    memcpy(key_seed + 32, random, 32);
    size_t need = sess->is_chacha ? (2 * 32 + 2 * 12) : (2 * sess->key_len + 2 * 4);
    if (sler_tls12_prf_h(sess->master, sizeof sess->master, "key expansion", key_seed,
                         sizeof key_seed, block, need, g_hash384) != 0)
        return fail_at(__LINE__, -1);

    size_t o = 0;
    memcpy(sess->client_key, block + o, sess->key_len); o += sess->key_len;
    memcpy(sess->server_key, block + o, sess->key_len); o += sess->key_len;
    size_t iv_len = sess->is_chacha ? 12 : 4;
    memcpy(sess->client_iv, block + o, iv_len); o += iv_len;
    memcpy(sess->server_iv, block + o, iv_len);

    /* ---- send ClientKeyExchange, ChangeCipherSpec, Finished */
    {
        uint8_t out[REC_MAX];
        out[0] = 22; out[1] = 0x03; out[2] = 0x03;
        put16(out + 3, (unsigned)cke_len);
        memcpy(out + 5, msg, cke_len);
        if (io->write_all(io->ctx, out, 5 + cke_len) != 0) { TRACE("write CKE failed"); return fail_at(__LINE__, -1); }

        uint8_t ccs[6] = { 20, 0x03, 0x03, 0, 1, 1 };
        if (io->write_all(io->ctx, ccs, sizeof ccs) != 0) { TRACE("write CCS failed"); return fail_at(__LINE__, -1); }
    }

    sler_tls12_rw cw, cr;
    sler_tls12_rw_init(&cw, sess, 1);
    sler_tls12_rw_init(&cr, sess, 0);

    {
        uint8_t h[64], verify[12], fin[16];
        tr_hash(&tr, h);
        if (sler_tls12_prf_h(sess->master, sizeof sess->master, "client finished", h,
                             g_hash384 ? 48 : 32, verify, sizeof verify, g_hash384) != 0)
            return fail_at(__LINE__, -1);
        fin[0] = 20; fin[1] = 0; fin[2] = 0; fin[3] = 12;
        memcpy(fin + 4, verify, 12);
        tr_add(&tr, fin, sizeof fin);

        uint8_t out[REC_MAX];
        size_t n = sler_tls12_seal(&cw, 22, fin, sizeof fin, out);
        if (io->write_all(io->ctx, out, n) != 0) { TRACE("write Finished failed"); return fail_at(__LINE__, -1); }
    }

    /* ---- server ChangeCipherSpec + Finished */
    {
        int got_ccs = 0;
        for (int guard = 0; guard < 4 && !got_ccs; guard++) {
            rec_len = 0;
            if (io->read_record(io->ctx, rec, sizeof rec, &rec_len) != 0) { TRACE("read while waiting for CCS failed"); return fail_at(__LINE__, -1); }
            if (rec_len >= 6 && rec[0] == 20) { got_ccs = 1; break; }
            if (rec_len >= 7 && rec[0] == 21) { TRACE("alert %u %u before CCS", rec[5], rec[6]); return fail_at(__LINE__, -2); }
            /* A NewSessionTicket read here goes into the transcript at this point -- after our own
             * Finished. Measured, not assumed: with the ticket appended at the end the server
             * Finished verifies; inserted before ClientKeyExchange it does not. OpenSSL writes the
             * ticket before its CCS but folds it into the handshake hash last, and Cloudflare's
             * behaviour matches, so this ordering is what peers actually compute. */
            if (rec[0] == 22 && rec_len > 9 && rec[5] == 4) {
                size_t mlen2 = ((size_t)rec[6] << 16) | ((size_t)rec[7] << 8) | rec[8];
                if (9 + mlen2 <= rec_len) tr_add(&tr, rec + 5, 4 + mlen2);
            }
            {
                const char *dump = getenv("SLER_TLS12_DUMP");
                if (dump && *dump && rec[0] == 22) {
                    char path[512];
                    snprintf(path, sizeof path, "%s.extra", dump);
                    FILE *f = fopen(path, "wb");
                    if (f) { fwrite(rec + 5, 1, rec_len - 5, f); fclose(f); }
                }
            }
            TRACE("record type %u len %zu hdr %02x%02x%02x%02x%02x%02x%02x%02x while waiting for CCS",
                  rec[0], rec_len, rec[0], rec[1], rec[2], rec[3], rec[4],
                  rec_len > 6 ? rec[5] : 0, rec_len > 7 ? rec[6] : 0, rec_len > 8 ? rec[7] : 0);
        }
        if (!got_ccs) { TRACE("no CCS from server"); return fail_at(__LINE__, -1); }

        rec_len = 0;
        if (io->read_record(io->ctx, rec, sizeof rec, &rec_len) != 0) { TRACE("read server Finished failed"); return fail_at(__LINE__, -1); }
        if (rec_len < 5 || rec[0] != 22) { TRACE("record type %u where Finished expected", rec_len >= 1 ? rec[0] : 0); return fail_at(__LINE__, -1); }

        uint8_t pt[REC_MAX];
        size_t pt_len = 0;
        if (sler_tls12_open(&cr, rec, rec_len, pt, &pt_len) != 0) { TRACE("server Finished tag FAILED"); return fail_at(__LINE__, -2); }
        if (pt_len < 16) return fail_at(__LINE__, -1);
        if (pt[0] != 20) return fail_at(__LINE__, -1);

        size_t body_len = ((size_t)pt[1] << 16) | ((size_t)pt[2] << 8) | pt[3];
        if (body_len != pt_len - 4) return fail_at(__LINE__, -1);

        uint8_t h[64], expect[12];
        tr_hash(&tr, h);
        if (sler_tls12_prf_h(sess->master, sizeof sess->master, "server finished", h,
                             g_hash384 ? 48 : 32, expect, sizeof expect, g_hash384) != 0)
            return fail_at(__LINE__, -1);
        if (memcmp(expect, pt + 4, 12) != 0) {
            TRACE("server Finished mismatch");
            /* Dump what we hashed and what the peer sent, so the disagreement can be located rather
             * than guessed at. */
            const char *dump = getenv("SLER_TLS12_DUMP");
            if (dump && *dump) {
                char path[512];
                snprintf(path, sizeof path, "%s.tr", dump);
                FILE *f = fopen(path, "wb");
                if (f) { fwrite(tr.buf, 1, tr.len, f); fclose(f); }
                snprintf(path, sizeof path, "%s.bin", dump);
                f = fopen(path, "wb");
                if (f) {
                    fwrite(sess->master, 1, 48, f);
                    fwrite(expect, 1, 12, f);
                    fwrite(pt + 4, 1, 12, f);
                    fclose(f);
                }
            }
            return fail_at(__LINE__, -2);
        }
        tr_add(&tr, pt, pt_len);
    }

    /* Hand the sequence numbers to the caller: one protected record has already gone each way. */
    sess->client_seq = cw.seq;
    sess->server_seq = cr.seq;

    if (tr.overflow) return fail_at(__LINE__, -4);
    return 0;
}

/* The public entry points. The first sends its own ClientHello; the second finishes a handshake whose
 * ClientHello the caller already put on the wire -- which is what the SSL_* shim needs, because it
 * sends one hello that offers TLS 1.3 and 1.2 together and only learns the answer afterwards. */
int sler_tls12_client_handshake(sler_tls12_io *io,
                                const char *sni,
                                const uint8_t random[32],
                                const uint8_t client_private[32],
                                sler_tls12_session *sess) {
    return sler_tls12_handshake_core(io, sni, random, client_private, sess, NULL, 0, 1);
}

int sler_tls12_client_handshake_after_hello(sler_tls12_io *io,
                                            const uint8_t *client_hello, size_t client_hello_len,
                                            const char *sni,
                                            const uint8_t random[32],
                                            const uint8_t client_private[32],
                                            sler_tls12_session *sess) {
    return sler_tls12_handshake_core(io, sni, random, client_private, sess,
                                     client_hello, client_hello_len, 0);
}
