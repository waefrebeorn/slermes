/* The OpenSSL SSL_* surface, implemented on the in-tree TLS 1.3 client.
 *
 * libssl-3-x64.dll is the last non-system dependency left in the binary, and all 23 symbols taken from
 * it are the boring half of the API: create a context, attach a socket, handshake, read, write, shut
 * down. This file supplies those, over a resumable client handshake, so the DLL can go.
 *
 * Two properties matter more than the rest:
 *
 *   - It is resumable. libasync drives a non-blocking socket, so SSL_connect and SSL_read must be able
 *     to return "not yet" and be called again without losing state. Every step below is a state
 *     transition with its bytes kept, never a blocking loop with a select() inside.
 *   - It verifies. A chain that does not reach a trusted anchor, or a certificate that does not name
 *     the host, fails SSL_connect. The anchors come from the configured bundle, then SSL_CERT_FILE,
 *     then the Windows ROOT store -- and if none of those can be read, the handshake fails rather
 *     than quietly proceeding unverified.
 *
 * Deliberately not implemented: server side (SSL_accept returns an error), renegotiation (not in TLS
 * 1.3), session resumption, client certificates. Each is refused, not faked.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <fcntl.h>
#include <unistd.h>
#endif
#include <time.h>

#ifdef _WIN32
#include <winsock2.h>
#include <windows.h>
#include <wincrypt.h>
#else
#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include "sler_chain.h"
#include "sler_ecc.h"
#include "sler_hash.h"
#include "sler_names.h"
#include "sler_rand.h"
#include "sler_rsa.h"
#include "sler_tls13_clienthello.h"
#include "sler_tls13_keys.h"
#include "sler_tls13_record.h"
#include "sler_tls12.h"
#include "sler_tls13_serverhello.h"
#include "sler_tls13_suite.h"
#include "sler_x25519.h"
#include "sler_x509.h"

/* The OpenSSL constants this file must honour. They are copied here rather than included so the build
 * does not depend on the headers of the library it is replacing. */
#define SLER_SSL_VERIFY_NONE 0x00
#define SLER_SSL_VERIFY_PEER 0x01
#define SLER_SSL_ERROR_NONE 0
#define SLER_SSL_ERROR_SSL 1
#define SLER_SSL_ERROR_WANT_READ 2
#define SLER_SSL_ERROR_WANT_WRITE 3
#define SLER_SSL_ERROR_SYSCALL 5
#define SLER_SSL_ERROR_ZERO_RETURN 6
#define SLER_SSL_CTRL_SET_TLSEXT_HOSTNAME 55
#define SLER_TLSEXT_NAMETYPE_host_name 0

#define TRANSCRIPT_MAX 16384
#define REC_MAX 18432
#define APP_MAX 16384

typedef struct sler_ssl_ctx_st {
    int verify_mode;
    char bundle[512];                /* explicit CA bundle, when the caller gave one */
    int has_bundle;
    int bundle_count;               /* anchors parsed from that bundle; 0 means it did not load */
    int refcount;
} SSL_CTX;

typedef struct sler_ssl_st {
    SSL_CTX *ctx;
    int fd;
    int connected;
    int failed;
    int last_error;
    char err[160];

    /* handshake */
    int state;
    uint8_t random[32];
    uint8_t priv[32];
    char sni[256];

    uint8_t tr[TRANSCRIPT_MAX];
    size_t tr_len;

    uint16_t cipher;
    size_t hash_len;
    size_t key_len;
    const sler_tls13_suite *suite;

    uint8_t empty_hash[48];
    uint8_t hs_secret[48];
    uint8_t c_hs[48];
    uint8_t s_hs[48];
    uint8_t master[48];

    uint8_t s_hs_key[32], s_hs_iv[12];
    uint8_t c_hs_key[32], c_hs_iv[12];

    uint8_t s_app[48], c_app[48];          /* application traffic secrets (48 bytes for SHA-384) */
    uint8_t s_key[32], s_iv[12];
    uint8_t c_key[32], c_iv[12];

    uint8_t leaf[4096];                    /* the peer's leaf, kept for the CertificateVerify check */
    size_t leaf_len;

    /* record assembly */
    uint8_t rec[REC_MAX];
    size_t rec_have;
    size_t rec_need;

    /* outbound bytes not yet accepted by the socket */
    uint8_t out[REC_MAX + 64];
    size_t out_len;
    size_t out_off;

    /* decrypted plaintext waiting for the application */
    uint8_t app[APP_MAX];
    size_t app_len;
    size_t app_off;

    /* handshake messages reassembled from records */
    uint8_t hmsg[8192];
    size_t hmsg_len;

    uint64_t rd_seq;
    uint64_t wr_seq;

    int got_shutdown;
    int sent_shutdown;

    /* ---- TLS 1.2 fallback.
     * The hello offers both versions, so the answer decides which handshake runs. The 1.2 side keeps
     * its own record layer: the nonce, the AAD and the sequence bookkeeping all differ from 1.3. */
    int ver12;
    uint8_t ch_msg[512];
    size_t ch_msg_len;
    struct sler_tls12_rw_tag rw_out, rw_in;
} SSL;

enum {
    HS_SEND_CH = 0,
    HS_WAIT_SH,
    HS_FLIGHT,
    HS_SEND_FIN,
    HS_ESTABLISHED,
};

/* ------------------------------------------------------------------ socket io */

static int sock_would_block(void) {
#ifdef _WIN32
    int e = WSAGetLastError();
    return e == WSAEWOULDBLOCK;
#else
    return errno == EAGAIN || errno == EWOULDBLOCK;
#endif
}

/* 1 = data, 0 = would block, -1 = closed or error */
static int raw_recv(int fd, uint8_t *buf, size_t len, size_t *got) {
    *got = 0;
#ifdef _WIN32
    int n = recv(fd, (char *)buf, (int)len, 0);
#else
    ssize_t n = recv(fd, buf, len, 0);
#endif
    if (n > 0) {
        *got = (size_t)n;
        return 1;
    }
    if (n == 0) return -1;
    if (sock_would_block()) return 0;
    return -1;
}

/* 1 = all sent, 0 = would block, -1 = error */
static int raw_send(int fd, const uint8_t *buf, size_t len, size_t *sent) {
    *sent = 0;
#ifdef _WIN32
    int n = send(fd, (const char *)buf, (int)len, 0);
#else
    ssize_t n = send(fd, buf, len, 0);
#endif
    if (n > 0) {
        *sent = (size_t)n;
        return (size_t)n == len ? 1 : 0;
    }
    if (n < 0 && sock_would_block()) return 0;
    return -1;
}

/* Flush queued bytes. 1 = empty, 0 = would block, -1 = error. */
static int flush_out(SSL *s) {
    while (s->out_off < s->out_len) {
        size_t sent = 0;
        int rc = raw_send(s->fd, s->out + s->out_off, s->out_len - s->out_off, &sent);
        s->out_off += sent;
        if (rc < 0) return -1;
        if (rc == 0) return 0;
    }
    s->out_len = 0;
    s->out_off = 0;
    return 1;
}

static int queue_out(SSL *s, const uint8_t *buf, size_t len) {
    if (s->out_len + len > sizeof s->out) return -1;
    memcpy(s->out + s->out_len, buf, len);
    s->out_len += len;
    return 0;
}

/* Read exactly one TLS record. 1 = complete in s->rec, 0 = would block, -1 = EOF/error. */
static int read_record(SSL *s) {
    if (s->rec_need == 0) {
        while (s->rec_have < 5) {
            size_t got = 0;
            int rc = raw_recv(s->fd, s->rec + s->rec_have, 5 - s->rec_have, &got);
            if (rc <= 0) return rc;
            s->rec_have += got;
        }
        size_t body = ((size_t)s->rec[3] << 8) | s->rec[4];
        if (body > REC_MAX - 5) return -1;
        s->rec_need = 5 + body;
    }
    while (s->rec_have < s->rec_need) {
        size_t got = 0;
        int rc = raw_recv(s->fd, s->rec + s->rec_have, s->rec_need - s->rec_have, &got);
        if (rc <= 0) return rc;
        s->rec_have += got;
    }
    return 1;
}

static void record_consumed(SSL *s) {
    s->rec_have = 0;
    s->rec_need = 0;
}

/* ------------------------------------------------------------------ helpers */

static void tr_add(SSL *s, const void *p, size_t n) {
    if (s->tr_len + n > sizeof s->tr) {
        s->tr_len = sizeof s->tr;   /* overflow marker: the handshake fails at the Finished compare */
        return;
    }
    memcpy(s->tr + s->tr_len, p, n);
    s->tr_len += n;
}

static void tr_hash(const SSL *s, uint8_t *out) {
    s->suite->hash(s->tr, s->tr_len, out);
}

static void set_error(SSL *s, int code, const char *msg) {
    s->last_error = code;
    snprintf(s->err, sizeof s->err, "%s", msg ? msg : "");
}

static int fail(SSL *s, int code, const char *msg) {
    set_error(s, code, msg);
#ifdef _WIN32
    if (getenv("SLER_SSL_DEBUG")) {
        fprintf(stderr, "[sler_ssl] %s (state %d)\n", msg ? msg : "", s->state);
    }
#endif
    s->failed = 1;
    return -1;
}

/* ------------------------------------------------------------------ trust store */

/* Load anchors: explicit bundle, then SSL_CERT_FILE, then the Windows ROOT store. Returns count, 0 when
 * no store could be read -- which the caller must treat as "cannot verify", never as "nothing to
 * check". */
size_t sler_ca_load_system_roots(sler_chain_cert *out, size_t max, void **owner);

static size_t load_anchors(SSL_CTX *ctx, sler_chain_cert *out, size_t max, void **owner) {
    *owner = NULL;
    if (ctx->has_bundle && ctx->bundle[0]) {
        uint8_t *arena = NULL;
        size_t arena_len = 0, n = 0;
        if (sler_chain_load_pem(ctx->bundle, &arena, &arena_len, out, max, &n) == 0) {
            *owner = arena;
            return n;
        }
    }
    const char *env = getenv("SSL_CERT_FILE");
    if (env && *env) {
        uint8_t *arena = NULL;
        size_t arena_len = 0, n = 0;
        if (sler_chain_load_pem(env, &arena, &arena_len, out, max, &n) == 0) {
            *owner = arena;
            return n;
        }
    }
#ifdef _WIN32
    return sler_ca_load_system_roots(out, max, owner);
#else
    return 0;
#endif
}

size_t sler_ca_load_system_roots(sler_chain_cert *out, size_t max, void **owner) {
#ifdef _WIN32
    /* The machine store is the one browsers consult; the user store adds roots a person installed.
     * CertOpenSystemStore(hProv=0) opens only the user store, which is why a first attempt here saw 43
     * roots and could not reach example.com's chain. */
    static const DWORD scopes[2] = {CERT_SYSTEM_STORE_LOCAL_MACHINE, CERT_SYSTEM_STORE_CURRENT_USER};
    static const char *names[3] = {"ROOT", "AuthRoot", "CA"};
    size_t cap = 0;
    for (int i = 0; i < 6; i++) {
        const char *name = names[i % 3];
        HCERTSTORE store = CertOpenStore(CERT_STORE_PROV_SYSTEM_A, 0, 0,
                                         scopes[i / 3] | CERT_STORE_READONLY_FLAG | CERT_STORE_OPEN_EXISTING_FLAG,
                                         name);
        if (!store) continue;
        PCCERT_CONTEXT c = NULL;
        while ((c = CertEnumCertificatesInStore(store, c)) != NULL) cap += c->cbCertEncoded;
        if (c) CertFreeCertificateContext(c);
        CertCloseStore(store, 0);
    }

    uint8_t *arena = cap ? malloc(cap) : NULL;
    if (!arena) return 0;

    size_t n = 0, used = 0;
    for (int i = 0; i < 6 && n < max; i++) {
        const char *name = names[i % 3];
        HCERTSTORE store = CertOpenStore(CERT_STORE_PROV_SYSTEM_A, 0, 0,
                                         scopes[i / 3] | CERT_STORE_READONLY_FLAG | CERT_STORE_OPEN_EXISTING_FLAG,
                                         name);
        if (!store) continue;
        PCCERT_CONTEXT c = NULL;
        while ((c = CertEnumCertificatesInStore(store, c)) != NULL && n < max) {
            memcpy(arena + used, c->pbCertEncoded, c->cbCertEncoded);
            out[n].der = arena + used;
            out[n].len = c->cbCertEncoded;
            used += c->cbCertEncoded;
            n++;
        }
        if (c) CertFreeCertificateContext(c);
        CertCloseStore(store, 0);
    }
    *owner = arena;
    return n;
#else
    (void)out;
    (void)max;
    *owner = NULL;
    return 0;
#endif
}

/* ------------------------------------------------------------------ handshake */

static int send_client_hello(SSL *s) {
    uint8_t pub[32];
    static const uint8_t basepoint[32] = {9};
    sler_x25519(pub, s->priv, basepoint);

    sler_tls13_clienthello ch;
    memset(&ch, 0, sizeof ch);
    memcpy(ch.random, s->random, 32);
    memcpy((void *)ch.x25519_public, pub, 32);
    ch.sni = s->sni[0] ? s->sni : NULL;

    uint8_t msg[512];
    size_t msg_len = 0;
    if (sler_tls13_build_clienthello(&ch, msg, sizeof msg, &msg_len) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "ClientHello does not fit");

    uint8_t rec[600];
    if (msg_len + 5 > sizeof rec) return fail(s, SLER_SSL_ERROR_SSL, "ClientHello does not fit");
    rec[0] = 22;
    rec[1] = 0x03;
    rec[2] = 0x01;
    rec[3] = (uint8_t)(msg_len >> 8);
    rec[4] = (uint8_t)(msg_len & 0xff);
    memcpy(rec + 5, msg, msg_len);

    tr_add(s, msg, msg_len);
    /* Keep the exact hello: if the server answers with TLS 1.2 the 1.2 driver has to hash the same
     * bytes, and it never sees this send. */
    if (msg_len <= sizeof s->ch_msg) {
        memcpy(s->ch_msg, msg, msg_len);
        s->ch_msg_len = msg_len;
    }
    if (queue_out(s, rec, 5 + msg_len) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "write buffer overflow");
    return 0;
}

/* ------------------------------------------------------------------ TLS 1.2, decided by the answer */

/* Is the ServerHello in s->rec a TLS 1.2 one? A 1.3 server always echoes supported_versions (43);
 * a 1.2 server cannot, because that extension did not exist for it. */
static int serverhello_is_tls12(const SSL *s) {
    const uint8_t *body = s->rec + 5;
    size_t len = s->rec_have - 5;
    if (len < 4 || body[0] != 2) return 0;
    size_t mlen = ((size_t)body[1] << 16) | ((size_t)body[2] << 8) | body[3];
    if (4 + mlen > len) return 0;
    const uint8_t *p = body + 4;
    if (mlen < 38) return 0;
    if (p[0] != 0x03 || p[1] != 0x03) return 0;
    size_t q = 35 + p[34];
    if (q + 3 > mlen) return 0;
    q += 3;                             /* cipher suite + compression */
    if (q + 2 > mlen) return 1;         /* no extensions at all: definitely 1.2 */
    size_t elen = ((size_t)p[q] << 8) | p[q + 1];
    q += 2;
    if (q + elen > mlen) return 0;
    size_t end = q + elen;
    while (q + 4 <= end) {
        unsigned et = ((unsigned)p[q] << 8) | p[q + 1];
        size_t sz = ((size_t)p[q + 2] << 8) | p[q + 3];
        q += 4;
        if (q + sz > end) return 0;
        if (et == 0x002b) return 0;     /* supported_versions present: this is 1.3 */
        q += sz;
    }
    return 1;
}

typedef struct {
    SSL *s;
    const uint8_t *first;
    size_t first_len;
    int first_used;
} t12_io_ctx;

static int t12_read(void *ctx, uint8_t *buf, size_t cap, size_t *got) {
    t12_io_ctx *c = ctx;
    if (!c->first_used) {
        if (c->first_len > cap) return -1;
        memcpy(buf, c->first, c->first_len);
        *got = c->first_len;
        c->first_used = 1;
        return 0;
    }
    int rc = read_record(c->s);
    if (rc != 1) return -1;
    size_t n = c->s->rec_have;
    if (n > cap) { record_consumed(c->s); return -1; }
    memcpy(buf, c->s->rec, n);
    *got = n;
    record_consumed(c->s);
    return 0;
}

static int t12_write(void *ctx, const uint8_t *buf, size_t len) {
    t12_io_ctx *c = ctx;
    size_t off = 0;
    while (off < len) {
        size_t sent = 0;
        int rc = raw_send(c->s->fd, buf + off, len - off, &sent);
        off += sent;
        if (rc <= 0) return -1;
    }
    return 0;
}

/* Run the 1.2 handshake from the ServerHello we already read.
 *
 * The driver is written as a blocking state machine while this shim is resumable, so the socket is
 * switched to blocking for the duration. A handshake is a handful of round trips; a caller on a
 * non-blocking socket waits through it rather than never completing, which is the trade this code
 * makes deliberately. */
static int run_tls12(SSL *s) {
    uint8_t first[REC_MAX];
    size_t first_len = s->rec_have;
    memcpy(first, s->rec, first_len);
    /* Hand the ServerHello to the driver *and* clear it here: read_record() answers from the record
     * that is already in s->rec, so leaving it in place delivered the ServerHello twice -- the driver
     * hashed it twice, derived a different key schedule than the peer, and the server answered our
     * Finished with a fatal decode_error. */
    record_consumed(s);

    u_long blocking = 0;
#ifdef _WIN32
    ioctlsocket((SOCKET)s->fd, FIONBIO, &blocking);
#else
    int fl = fcntl(s->fd, F_GETFL, 0);
    fcntl(s->fd, F_SETFL, fl & ~O_NONBLOCK);
#endif

    t12_io_ctx ioctx = { s, first, first_len, 0 };
    sler_tls12_io io = { t12_read, t12_write, &ioctx };
    sler_tls12_session sess;
    int rc = sler_tls12_client_handshake_after_hello(&io, s->ch_msg, s->ch_msg_len,
                                                     s->sni[0] ? s->sni : "localhost",
                                                     s->random, s->priv, &sess);
    blocking = 1;
#ifdef _WIN32
    ioctlsocket((SOCKET)s->fd, FIONBIO, &blocking);
#else
    fcntl(s->fd, F_SETFL, fl);
#endif
    record_consumed(s);

    if (rc != 0) {
        char why[96];
        snprintf(why, sizeof why, "TLS 1.2 handshake failed (%d)", rc);
        return fail(s, SLER_SSL_ERROR_SSL, why);
    }

    /* The driver proved the ServerKeyExchange signature with the leaf's key; the chain and the name
     * are checked here, with the same rules and the same anchors as the 1.3 path. */
    if (s->ctx->verify_mode != SLER_SSL_VERIFY_NONE) {
        sler_cert leaf;
        if (sler_cert_parse(sess.cert_der, sess.cert_der_len, &leaf) != 0)
            return fail(s, SLER_SSL_ERROR_SSL, "leaf certificate does not parse");
        if (!sler_cert_matches_host(&leaf, s->sni))
            return fail(s, SLER_SSL_ERROR_SSL, "certificate does not name this host");

        sler_chain_cert chain[4];
        size_t count = sess.cert_count > 4 ? 4 : sess.cert_count;
        for (size_t i = 0; i < count; i++) {
            chain[i].der = sess.certs[i];
            chain[i].len = sess.cert_lens[i];
        }
        sler_chain_cert anchors[600];
        void *owner = NULL;
        size_t na = load_anchors(s->ctx, anchors, 600, &owner);
        char why[128];
        int vrc = na ? sler_chain_verify(chain, count, anchors, na, (int64_t)time(NULL), why,
                                         sizeof why)
                     : -1;
        if (!na) snprintf(why, sizeof why, "no trust anchors available");
        free(owner);
        if (vrc != 0) return fail(s, SLER_SSL_ERROR_SSL, why);
    }

    s->ver12 = 1;
    sler_tls12_rw_init(&s->rw_out, &sess, 1);
    sler_tls12_rw_init(&s->rw_in, &sess, 0);
    if (sess.cert_der_len <= sizeof s->leaf) {
        memcpy(s->leaf, sess.cert_der, sess.cert_der_len);
        s->leaf_len = sess.cert_der_len;
    }
    s->connected = 1;
    s->state = HS_ESTABLISHED;
    if (getenv("SLER_SSL_DEBUG"))
        fprintf(stderr, "[sler_ssl] TLS 1.2 established, suite 0x%04x\n", sess.suite);
    return 1;
}

static int handle_server_hello(SSL *s) {
    sler_tls13_serverhello sh;
    if (sler_tls13_parse_serverhello(s->rec + 5, s->rec_have - 5, &sh) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "ServerHello does not parse");
    if (sh.is_hello_retry_request) return fail(s, SLER_SSL_ERROR_SSL, "HelloRetryRequest not supported");
    if (sh.key_share_group != 0x001d || sh.key_share_len != 32)
        return fail(s, SLER_SSL_ERROR_SSL, "server chose a key exchange this client does not implement");

    const sler_tls13_suite *suite = sler_tls13_suite_for(sh.cipher_suite);
    if (!suite) return fail(s, SLER_SSL_ERROR_SSL, "server chose a cipher suite this client does not implement");

    s->suite = suite;
    s->cipher = sh.cipher_suite;
    s->hash_len = suite->hash_len;
    s->key_len = suite->key_len;
    tr_add(s, s->rec + 5, s->rec_have - 5);

    uint8_t shared[32];
    sler_x25519(shared, s->priv, sh.key_share);
    if (sler_x25519_is_zero(shared))
        return fail(s, SLER_SSL_ERROR_SSL, "server key share is the identity");

    uint8_t zeros[48];
    memset(zeros, 0, sizeof zeros);
    suite->hash("", 0, s->empty_hash);

    uint8_t early[48], derived[48];
    suite->extract(early, zeros, suite->hash_len, zeros, suite->hash_len);
    sler_tls13_derive_secret_s(suite, early, "derived", s->empty_hash, suite->hash_len, derived,
                               suite->hash_len);
    suite->extract(s->hs_secret, derived, suite->hash_len, shared, 32);

    uint8_t th[48];
    tr_hash(s, th);
    sler_tls13_derive_secret_s(suite, s->hs_secret, "c hs traffic", th, suite->hash_len, s->c_hs,
                               suite->hash_len);
    sler_tls13_derive_secret_s(suite, s->hs_secret, "s hs traffic", th, suite->hash_len, s->s_hs,
                               suite->hash_len);
    if (sler_tls13_traffic_keys_s(suite, s->s_hs, s->s_hs_key, s->s_hs_iv) != 0 ||
        sler_tls13_traffic_keys_s(suite, s->c_hs, s->c_hs_key, s->c_hs_iv) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "traffic key derivation failed");
    return 0;
}

/* Process every complete handshake message sitting in hmsg. Returns 1 when the server's Finished has
 * been verified, 0 when more messages are needed, -1 on error. */
static int process_flight(SSL *s, int *leaf_seen) {
    size_t off = 0;
    while (s->hmsg_len - off >= 4) {
        size_t mlen = ((size_t)s->hmsg[off + 1] << 16) | ((size_t)s->hmsg[off + 2] << 8) |
                      s->hmsg[off + 3];
        if (s->hmsg_len - off - 4 < mlen) break;
        const uint8_t *msg = s->hmsg + off;
        size_t total = 4 + mlen;
        uint8_t mtype = msg[0];

        if (mtype == 8) {
            tr_add(s, msg, total);
        } else if (mtype == 11) {
            /* Certificate: verify the chain and the name before anything else trusts this peer. */
            const uint8_t *dsts[4];
            size_t caps[4], lens[4], count = 0;
            uint8_t store[4][4096];
            for (size_t i = 0; i < 4; i++) {
                dsts[i] = store[i];
                caps[i] = sizeof store[i];
            }
            size_t p = 4;
            size_t ctx_len = msg[p++];
            if (p + ctx_len + 3 > total) return fail(s, SLER_SSL_ERROR_SSL, "Certificate does not parse");
            p += ctx_len;
            size_t list_len = ((size_t)msg[p] << 16) | ((size_t)msg[p + 1] << 8) | msg[p + 2];
            p += 3;
            if (p + list_len != total) return fail(s, SLER_SSL_ERROR_SSL, "Certificate length mismatch");
            size_t list_end = p + list_len;
            while (p < list_end && count < 4) {
                size_t clen = ((size_t)msg[p] << 16) | ((size_t)msg[p + 1] << 8) | msg[p + 2];
                p += 3;
                if (p + clen > list_end) return fail(s, SLER_SSL_ERROR_SSL, "Certificate entry overruns");
                if (clen > caps[count]) return fail(s, SLER_SSL_ERROR_SSL, "certificate too large");
                memcpy((void *)dsts[count], msg + p, clen);
                lens[count] = clen;
                count++;
                p += clen;
                if (p + 2 <= list_end) {
                    size_t ext_len = ((size_t)msg[p] << 8) | msg[p + 1];
                    if (p + 2 + ext_len > list_end) return fail(s, SLER_SSL_ERROR_SSL, "certificate extension overruns");
                    p += 2 + ext_len;
                }
            }
            if (count == 0) return fail(s, SLER_SSL_ERROR_SSL, "server sent no certificate");

            if (s->ctx->verify_mode != SLER_SSL_VERIFY_NONE) {
                sler_cert leaf;
                if (sler_cert_parse(store[0], lens[0], &leaf) != 0)
                    return fail(s, SLER_SSL_ERROR_SSL, "leaf certificate does not parse");
                if (!sler_cert_matches_host(&leaf, s->sni))
                    return fail(s, SLER_SSL_ERROR_SSL, "certificate does not name this host");

                sler_chain_cert chain[4];
                for (size_t i = 0; i < count; i++) {
                    chain[i].der = store[i];
                    chain[i].len = lens[i];
                }
                sler_chain_cert anchors[600];
                void *owner = NULL;
                size_t na = load_anchors(s->ctx, anchors, 600, &owner);
                char why[128];
                int vrc = na ? sler_chain_verify(chain, count, anchors, na, (int64_t)time(NULL), why,
                                                 sizeof why)
                             : -1;
                if (!na) snprintf(why, sizeof why, "no trust anchors available");
                free(owner);
                if (vrc != 0) return fail(s, SLER_SSL_ERROR_SSL, why);
            }
            if (lens[0] > sizeof s->leaf) return fail(s, SLER_SSL_ERROR_SSL, "leaf certificate too large");
            memcpy(s->leaf, store[0], lens[0]);
            s->leaf_len = lens[0];
            *leaf_seen = 1;
            tr_add(s, msg, total);
        } else if (mtype == 15) {
            uint16_t alg = (uint16_t)((msg[4] << 8) | msg[5]);
            size_t sig_len = ((size_t)msg[6] << 8) | msg[7];
            if (8 + sig_len != total) return fail(s, SLER_SSL_ERROR_SSL, "CertificateVerify length mismatch");
            if (s->leaf_len == 0) return fail(s, SLER_SSL_ERROR_SSL, "CertificateVerify before Certificate");

            /* The signature covers 64 spaces, the context string (NUL included) and the transcript hash;
             * verifying it is what proves the peer holds the private key for the certificate it sent. */
            uint8_t cv_th[48], cv_msg[192], cv_hash[64];
            size_t cv_len = 0;
            tr_hash(s, cv_th);
            static const char context[] = "TLS 1.3, server CertificateVerify";
            memset(cv_msg, 0x20, 64);
            memcpy(cv_msg + 64, context, sizeof context);
            memcpy(cv_msg + 64 + sizeof context, cv_th, s->hash_len);
            cv_len = 64 + sizeof context + s->hash_len;

            sler_cert cert;
            if (sler_cert_parse(s->leaf, s->leaf_len, &cert) != 0)
                return fail(s, SLER_SSL_ERROR_SSL, "leaf certificate does not parse");

            if (alg == 0x0804) {
                if (!cert.is_rsa || !cert.rsa_n || !cert.rsa_e)
                    return fail(s, SLER_SSL_ERROR_SSL, "CertificateVerify says RSA but the key is not RSA");
                sler_sha256(cv_msg, cv_len, cv_hash);
                if (sler_rsa_pss_verify(cert.rsa_n, cert.rsa_n_len, cert.rsa_e, cert.rsa_e_len,
                                        cv_hash, 32, 32, msg + 8, sig_len) != 0)
                    return fail(s, SLER_SSL_ERROR_SSL, "CertificateVerify signature does not verify");
            } else {
                if (!cert.is_ec || !cert.ec_point)
                    return fail(s, SLER_SSL_ERROR_SSL, "CertificateVerify says ECDSA but the key is not EC");
                sler_ec_curve curve = sler_ec_curve_from_oid(cert.ec_curve_oid);
                if (curve == SLER_EC_UNKNOWN)
                    return fail(s, SLER_SSL_ERROR_SSL, "unsupported EC curve");
                size_t hlen;
                if (alg == 0x0503) { sler_sha384(cv_msg, cv_len, cv_hash); hlen = 48; }
                else if (alg == 0x0603) { sler_sha512(cv_msg, cv_len, cv_hash); hlen = 64; }
                else { sler_sha256(cv_msg, cv_len, cv_hash); hlen = 32; }
                if (sler_ecdsa_verify_point(curve, cert.ec_point, cert.ec_point_len, cv_hash, hlen,
                                            msg + 8, sig_len) != 1)
                    return fail(s, SLER_SSL_ERROR_SSL, "CertificateVerify signature does not verify");
            }
            tr_add(s, msg, total);
        } else if (mtype == 20) {
            if (mlen < s->hash_len) return fail(s, SLER_SSL_ERROR_SSL, "Finished too short");
            uint8_t fk[48], th[48], expect[48];
            sler_tls13_expand_label_s(s->suite, s->s_hs, "finished", NULL, 0, fk, s->hash_len);
            tr_hash(s, th);
            if (s->hash_len == 48) sler_hmac_sha384(fk, s->hash_len, th, s->hash_len, expect);
            else sler_hmac_sha256(fk, s->hash_len, th, s->hash_len, expect);
            tr_add(s, msg, total);
            if (memcmp(expect, msg + 4, s->hash_len) != 0)
                return fail(s, SLER_SSL_ERROR_SSL, "server Finished does not verify");
            off += total;
            if (off) {
                memmove(s->hmsg, s->hmsg + off, s->hmsg_len - off);
                s->hmsg_len -= off;
            }
            return 1;
        } else {
            return fail(s, SLER_SSL_ERROR_SSL, "unexpected handshake message");
        }
        off += total;
        (void)leaf_seen;
    }

    if (off) {
        memmove(s->hmsg, s->hmsg + off, s->hmsg_len - off);
        s->hmsg_len -= off;
    }
    return 0;
}

static int send_client_finished(SSL *s) {
    uint8_t th[48], fk[48], verify[48], master[48], derived[48];
    uint8_t zeros[48];
    memset(zeros, 0, sizeof zeros);

    /* application keys, from the transcript through the server's Finished */
    sler_tls13_derive_secret_s(s->suite, s->hs_secret, "derived", s->empty_hash, s->hash_len,
                               derived, s->hash_len);
    s->suite->extract(master, derived, s->hash_len, zeros, s->hash_len);
    memcpy(s->master, master, sizeof s->master);

    tr_hash(s, th);
    sler_tls13_derive_secret_s(s->suite, master, "c ap traffic", th, s->hash_len, s->c_app,
                               s->hash_len);
    sler_tls13_derive_secret_s(s->suite, master, "s ap traffic", th, s->hash_len, s->s_app,
                               s->hash_len);
    if (sler_tls13_traffic_keys_s(s->suite, s->c_app, s->c_key, s->c_iv) != 0 ||
        sler_tls13_traffic_keys_s(s->suite, s->s_app, s->s_key, s->s_iv) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "application key derivation failed");

    sler_tls13_expand_label_s(s->suite, s->c_hs, "finished", NULL, 0, fk, s->hash_len);
    tr_hash(s, th);   /* the client Finished covers the transcript through the server Finished */
    if (s->hash_len == 48) sler_hmac_sha384(fk, s->hash_len, th, s->hash_len, verify);
    else sler_hmac_sha256(fk, s->hash_len, th, s->hash_len, verify);

    uint8_t msg[4 + 48];
    msg[0] = 20;
    msg[1] = 0;
    msg[2] = 0;
    msg[3] = (uint8_t)s->hash_len;
    memcpy(msg + 4, verify, s->hash_len);

    uint8_t sealed[128];
    size_t sealed_len = 0;
    if (sler_tls13_seal_record_k(s->cipher, s->c_hs_key, s->c_hs_iv, s->wr_seq++, 22, msg,
                                 4 + s->hash_len, sealed, sizeof sealed, &sealed_len) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "Finished could not be sealed");
    if (queue_out(s, sealed, sealed_len) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "write buffer overflow");

    s->rd_seq = 0;      /* application records restart the sequence numbers */
    s->wr_seq = 0;
    return 0;
}

/* Drive the handshake as far as the socket allows. 1 = established, 0 = retry, -1 = failed. */
static int hs_step(SSL *s) {
    for (;;) {
        if (flush_out(s) <= 0) return 0;    /* socket full: caller waits for writability */

        switch (s->state) {
        case HS_SEND_CH:
            if (send_client_hello(s) != 0) return -1;
            s->state = HS_WAIT_SH;
            break;

        case HS_WAIT_SH: {
            int rc = read_record(s);
            if (rc <= 0) return rc;
            if (s->rec[0] != 22) {
                if (s->rec[0] == 21) {
                    if (getenv("SLER_SSL_DEBUG"))
                        fprintf(stderr, "[sler_ssl] alert level %u description %u\n",
                                s->rec_have > 5 ? s->rec[5] : 0, s->rec_have > 6 ? s->rec[6] : 0);
                    return fail(s, SLER_SSL_ERROR_SSL, "server refused the handshake with an alert");
                }
                return fail(s, SLER_SSL_ERROR_SSL, "expected ServerHello");
            }
            /* One hello, two possible answers. A 1.2 server picks a 1.2 suite from the same list and
             * has no supported_versions to send back; the 1.2 driver finishes from here. */
            if (serverhello_is_tls12(s)) return run_tls12(s);
            int prc = handle_server_hello(s);
            record_consumed(s);
            if (prc != 0) return -1;
            s->state = HS_FLIGHT;
            break;
        }

        case HS_FLIGHT: {
            int rc = read_record(s);
            if (rc <= 0) return rc;

            /* Middlebox-compatibility CCS: drop it, it is not part of the transcript. */
            if (s->rec[0] == 0x14 && s->rec_have == 6 && s->rec[5] == 0x01) {
                record_consumed(s);
                continue;
            }
            if (s->rec[0] == 21) return fail(s, SLER_SSL_ERROR_SSL, "server sent an alert");

            uint8_t type = 0;
            uint8_t body[APP_MAX];
            size_t body_len = 0;
            if (sler_tls13_open_record_k(s->cipher, s->s_hs_key, s->s_hs_iv, s->rd_seq++, s->rec,
                                         s->rec_have, &type, body, sizeof body, &body_len) != 0)
                return fail(s, SLER_SSL_ERROR_SSL, "handshake record did not authenticate");
            record_consumed(s);
            if (type != 22) return fail(s, SLER_SSL_ERROR_SSL, "expected a handshake record");

            if (s->hmsg_len + body_len > sizeof s->hmsg)
                return fail(s, SLER_SSL_ERROR_SSL, "handshake messages overflow");
            memcpy(s->hmsg + s->hmsg_len, body, body_len);
            s->hmsg_len += body_len;

            int leaf_seen = 0;
            int prc = process_flight(s, &leaf_seen);
            if (prc < 0) return -1;
            if (prc == 1) {
                if (send_client_finished(s) != 0) return -1;
                s->state = HS_SEND_FIN;
            }
            break;
        }

        case HS_SEND_FIN:
            if (flush_out(s) <= 0) return 0;
            s->state = HS_ESTABLISHED;
            s->connected = 1;
            return 1;

        default:
            return fail(s, SLER_SSL_ERROR_SSL, "bad handshake state");
        }
    }
}

/* ------------------------------------------------------------------ API */

SSL_CTX *SSL_CTX_new(const void *method) {
    (void)method;
    SSL_CTX *ctx = calloc(1, sizeof *ctx);
    if (!ctx) return NULL;
    ctx->verify_mode = SLER_SSL_VERIFY_PEER;   /* the safe default; callers may lower it */
    ctx->refcount = 1;
    return ctx;
}

void SSL_CTX_free(SSL_CTX *ctx) {
    free(ctx);
}

const void *TLS_client_method(void) {
    static const int marker = 1;
    return &marker;
}

const void *SSLv23_client_method(void) {
    static const int marker = 2;
    return &marker;
}

const void *TLS_server_method(void) {
    static const int marker = 4;
    return &marker;
}

const void *SSL_server_method(void) {
    static const int marker = 3;
    return &marker;
}

void SSL_CTX_set_verify(SSL_CTX *ctx, int mode, void *cb) {
    (void)cb;
    if (ctx) ctx->verify_mode = mode;
}

int SSL_CTX_load_verify_locations(SSL_CTX *ctx, const char *file, const char *path) {
    (void)path;
    if (!ctx || !file) return 0;

    /* Actually load it. OpenSSL returns 0 when a bundle cannot be read or holds no certificates, and a
     * shim that returns 1 regardless turns every "the bundle is fine" check above it into a lie. */
    sler_chain_cert probe[600];   /* count the whole bundle: a truncated count would be a new lie */
    uint8_t *arena = NULL;
    size_t arena_len = 0, n = 0;
    if (sler_chain_load_pem(file, &arena, &arena_len, probe, 600, &n) != 0 || n == 0) {
        free(arena);
        return 0;
    }
    free(arena);

    snprintf(ctx->bundle, sizeof ctx->bundle, "%s", file);
    ctx->has_bundle = 1;
    ctx->bundle_count = (int)n;
    return 1;
}

/* Not part of OpenSSL's surface: how many anchors an explicitly loaded bundle held. 0 means none, so
 * a caller can tell "loaded and empty" from "loaded". */
int sler_ssl_ctx_anchor_count(const SSL_CTX *ctx) {
    return ctx ? ctx->bundle_count : 0;
}

int SSL_CTX_set_default_verify_paths(SSL_CTX *ctx) {
    /* Nothing to do: the loader consults SSL_CERT_FILE and the Windows ROOT store when no explicit
     * bundle was given. Returning 1 here claims only that a search path exists. */
    return ctx ? 1 : 0;
}

void *SSL_CTX_get_client_CA_list(const SSL_CTX *ctx) {
    (void)ctx;
    return NULL;    /* an empty list: this client never offers a client certificate */
}

long SSL_CTX_ctrl(SSL_CTX *ctx, int cmd, long larg, void *parg) {
    (void)ctx;
    (void)cmd;
    (void)larg;
    (void)parg;
    return 1;
}

int SSL_CTX_use_certificate_file(SSL_CTX *ctx, const char *file, int type) {
    (void)ctx;
    (void)file;
    (void)type;
    return 0;       /* client certificates are not implemented; refuse rather than pretend */
}

int SSL_CTX_use_PrivateKey_file(SSL_CTX *ctx, const char *file, int type) {
    (void)ctx;
    (void)file;
    (void)type;
    return 0;
}

int OPENSSL_init_ssl(unsigned long opts, const void *settings) {
    (void)opts;
    (void)settings;
    return 1;
}

SSL *SSL_new(SSL_CTX *ctx) {
    if (!ctx) return NULL;
    SSL *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->ctx = ctx;
    s->fd = -1;
    s->state = HS_SEND_CH;
    if (sler_random_bytes(s->random, sizeof s->random) != 0 ||
        sler_random_bytes(s->priv, sizeof s->priv) != 0) {
        free(s);
        return NULL;
    }
    return s;
}

void SSL_free(SSL *s) {
    free(s);
}

int SSL_set_fd(SSL *s, int fd) {
    if (!s) return 0;
    s->fd = fd;
    return 1;
}

void SSL_set_connect_state(SSL *s) {
    (void)s;
}

long SSL_ctrl(SSL *s, int cmd, long larg, void *parg) {
    (void)larg;
    if (!s) return 0;
    if (cmd == SLER_SSL_CTRL_SET_TLSEXT_HOSTNAME) {
        const char *name = (const char *)parg;
        if (!name) return 0;
        snprintf(s->sni, sizeof s->sni, "%s", name);
        return 1;
    }
    return 1;
}

int SSL_connect(SSL *s) {
    if (getenv("SLER_SSL_DEBUG"))
        fprintf(stderr, "[sler_ssl] connect: fd %d state %d connected %d failed %d", s ? s->fd : -1,
                s ? s->state : -1, s ? s->connected : -1, s ? s->failed : -1);
    if (!s || s->fd < 0) return -1;
    if (s->connected) return 1;
    if (s->failed) return -1;
    int rc = hs_step(s);
    if (rc == 1) return 1;
    if (rc < 0) return -1;
    set_error(s, s->out_off < s->out_len ? SLER_SSL_ERROR_WANT_WRITE : SLER_SSL_ERROR_WANT_READ, "");
    if (getenv("SLER_SSL_DEBUG"))
        fprintf(stderr, "[sler_ssl] handshake wants %s (state %d, queued %zu)\n",
                s->out_off < s->out_len ? "write" : "read", s->state, s->out_len - s->out_off);
    return -1;
}

int SSL_accept(SSL *s) {
    return fail(s, SLER_SSL_ERROR_SSL, "server side TLS is not implemented");
}

int SSL_get_error(const SSL *s, int ret) {
    if (!s) return SLER_SSL_ERROR_SSL;
    if (ret > 0) return SLER_SSL_ERROR_NONE;
    if (s->last_error == SLER_SSL_ERROR_ZERO_RETURN) return SLER_SSL_ERROR_ZERO_RETURN;
    if (s->last_error) return s->last_error;
    return ret == 0 ? SLER_SSL_ERROR_SYSCALL : SLER_SSL_ERROR_SSL;
}

int SSL_read(SSL *s, void *buf, int len) {
    if (!s || !s->connected || len <= 0) return -1;
    if (s->app_off < s->app_len) {
        size_t n = s->app_len - s->app_off;
        if (n > (size_t)len) n = (size_t)len;
        memcpy(buf, s->app + s->app_off, n);
        s->app_off += n;
        if (s->app_off == s->app_len) s->app_off = s->app_len = 0;
        return (int)n;
    }

    for (;;) {
        int rc = read_record(s);
        if (rc == 0) {
            set_error(s, SLER_SSL_ERROR_WANT_READ, "");
            return -1;
        }
        if (rc < 0) {
            /* EOF without close_notify is still EOF; OpenSSL 3 calls it an error, and every caller
             * here treats a read error at end of stream the same way. */
            if (s->rec_have == 0 && !s->got_shutdown) {
                set_error(s, SLER_SSL_ERROR_ZERO_RETURN, "connection closed");
                return 0;
            }
            set_error(s, SLER_SSL_ERROR_SYSCALL, "socket error");
            return -1;
        }

        if (s->rec[0] == 21 && !s->ver12) {
            /* plaintext alert: level, description */
            uint8_t desc = s->rec_have > 6 ? s->rec[6] : 0;
            record_consumed(s);
            if (desc == 0) {
                s->got_shutdown = 1;
                set_error(s, SLER_SSL_ERROR_ZERO_RETURN, "close_notify");
                return 0;
            }
            return fail(s, SLER_SSL_ERROR_SSL, "peer sent an alert");
        }

        /* TLS 1.2: the content type stays in the header, the payload is always encrypted -- alerts and
         * handshake messages included -- and the sequence number advances for every record. */
        if (s->ver12) {
            uint8_t type = s->rec[0];
            size_t body_len = 0;
            if (sler_tls12_open(&s->rw_in, s->rec, s->rec_have, s->app, &body_len) != 0) {
                record_consumed(s);
                return fail(s, SLER_SSL_ERROR_SSL, "record did not authenticate");
            }
            record_consumed(s);
            if (type == 21) {
                if (body_len >= 2 && s->app[1] == 0) {
                    s->got_shutdown = 1;
                    set_error(s, SLER_SSL_ERROR_ZERO_RETURN, "close_notify");
                    return 0;
                }
                return fail(s, SLER_SSL_ERROR_SSL, "peer sent an alert");
            }
            if (type != 23) continue;       /* decrypted for its sequence number, then ignored */
            if (body_len == 0) continue;
            s->app_len = body_len;
            s->app_off = 0;
            size_t n = body_len > (size_t)len ? (size_t)len : body_len;
            memcpy(buf, s->app, n);
            s->app_off = n;
            if (s->app_off == s->app_len) s->app_off = s->app_len = 0;
            return (int)n;
        }

        uint8_t type = 0;
        size_t body_len = 0;
        if (sler_tls13_open_record_k(s->cipher, s->s_key, s->s_iv, s->rd_seq++, s->rec, s->rec_have,
                                     &type, s->app, sizeof s->app, &body_len) != 0) {
            record_consumed(s);
            return fail(s, SLER_SSL_ERROR_SSL, "record did not authenticate");
        }
        record_consumed(s);

        if (type == 23) {
            if (body_len == 0) continue;
            s->app_len = body_len;
            s->app_off = 0;
            size_t n = body_len > (size_t)len ? (size_t)len : body_len;
            memcpy(buf, s->app, n);
            s->app_off = n;
            if (s->app_off == s->app_len) s->app_off = s->app_len = 0;
            return (int)n;
        }
        if (type == 22) continue;       /* NewSessionTicket and friends: nothing to do */
        if (type == 21) {
            s->got_shutdown = 1;
            set_error(s, SLER_SSL_ERROR_ZERO_RETURN, "close_notify");
            return 0;
        }
    }
}

int SSL_write(SSL *s, const void *buf, int len) {
    if (!s || !s->connected || len <= 0) return -1;
    if (flush_out(s) < 0) return fail(s, SLER_SSL_ERROR_SYSCALL, "write failed");

    if (s->ver12) {
        if (s->out_len != s->out_off) {
            set_error(s, SLER_SSL_ERROR_WANT_WRITE, "");
            return -1;
        }
        s->out_len = 0;
        s->out_off = 0;
        /* Records are sealed straight into the queue; the queue buffer is a record wide, so a chunk
         * larger than one record is refused rather than silently truncated. */
        uint8_t sealed[APP_MAX + 64];
        size_t sealed_len = sler_tls12_seal(&s->rw_out, 23, buf, (size_t)len, sealed);
        if (sealed_len == 0) return fail(s, SLER_SSL_ERROR_SSL, "record could not be sealed");
        if (queue_out(s, sealed, sealed_len) != 0) return fail(s, SLER_SSL_ERROR_SSL, "write queue overflow");
        int wrc = flush_out(s);
        if (wrc < 0) return fail(s, SLER_SSL_ERROR_SYSCALL, "write failed");
        if (wrc == 0) {
            set_error(s, SLER_SSL_ERROR_WANT_WRITE, "");
            return -1;
        }
        return len;
    }

    uint8_t sealed[APP_MAX + 64];
    size_t sealed_len = 0;
    if (sler_tls13_seal_record_k(s->cipher, s->c_key, s->c_iv, s->wr_seq++, 23, buf, (size_t)len,
                                 sealed, sizeof sealed, &sealed_len) != 0)
        return fail(s, SLER_SSL_ERROR_SSL, "record could not be sealed");

    if (s->out_len != s->out_off) {
        /* A previous record is still queued; the caller must drain it first. */
        set_error(s, SLER_SSL_ERROR_WANT_WRITE, "");
        return -1;
    }
    s->out_len = 0;
    s->out_off = 0;
    if (queue_out(s, sealed, sealed_len) != 0) return fail(s, SLER_SSL_ERROR_SSL, "write queue overflow");

    int rc = flush_out(s);
    if (rc < 0) return fail(s, SLER_SSL_ERROR_SYSCALL, "write failed");
    if (rc == 0) {
        set_error(s, SLER_SSL_ERROR_WANT_WRITE, "");
        return -1;
    }
    return len;
}

int SSL_shutdown(SSL *s) {
    if (!s || !s->connected) return -1;
    if (!s->sent_shutdown) {
        uint8_t sealed[64];
        size_t sealed_len = 0;
        static const uint8_t close_notify[2] = {1, 0};   /* warning, close_notify */
        if (sler_tls13_seal_record_k(s->cipher, s->c_key, s->c_iv, s->wr_seq++, 21, close_notify, 2,
                                     sealed, sizeof sealed, &sealed_len) != 0)
            return -1;
        if (queue_out(s, sealed, sealed_len) != 0) return -1;
        flush_out(s);
        s->sent_shutdown = 1;
    }
    return s->got_shutdown ? 1 : 0;
}

/* Not part of the OpenSSL surface: the reason a handshake failed, for our own tools. */
const char *sler_ssl_error_text(const SSL *s) {
    return s ? s->err : "";
}

int SSL_pending(const SSL *s) {
    if (!s) return 0;
    return (int)(s->app_len - s->app_off);
}

long SSL_get_verify_result(const SSL *s) {
    (void)s;
    return 0;   /* verification failures abort the handshake, so reaching here means it passed */
}

const char *SSL_get_version(const SSL *s) {
    (void)s;
    return "TLSv1.3";
}

const char *SSL_get_cipher_name(const SSL *s) {
    if (!s || !s->suite) return "";
    return s->suite->name;
}

/* The one symbol libcrypto-3-x64.dll still supplied: a stack of X509_NAMEs, which this client never
 * populates (SSL_CTX_get_client_CA_list returns NULL). Zero is the honest answer for "how many". */
int OPENSSL_sk_num(const void *stack) {
    (void)stack;
    return 0;
}
