/* tls13_probe: run the in-tree TLS 1.3 client against a real server over TCP.
 *
 * This is the tool that turns "matches the trace" into "works". It performs a real handshake with
 * the driver, sends one HTTP/1.1 HEAD request over the negotiated keys, and prints what came back.
 *
 * What it reports is measured, not assumed: the negotiated cipher suite, the certificate's subject,
 * the size of the server's first application-data record, and the status line. A refusal prints the
 * driver's result code, because -3 (unsupported) and -2 (verification failed) mean very different
 * things and conflating them is how a security bug looks like a compatibility bug.
 *
 * Usage: tls13_probe <host> [port]      (port defaults to 443)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#include "sler_rand.h"
#include "sler_chain.h"
#include "sler_names.h"
#include "sler_tls13_handshake.h"
#include "sler_tls13_record.h"
#include "sler_x509.h"

/* ---------------------------------------------------------------- socket io */

typedef struct {
    SOCKET s;
} sock_ctx;

static int recv_all(SOCKET s, uint8_t *buf, size_t len) {
    size_t got = 0;
    while (got < len) {
        int n = recv(s, (char *)buf + got, (int)(len - got), 0);
        if (n <= 0) return -1;
        got += (size_t)n;
    }
    return 0;
}

static int sock_read_record(void *ctx, uint8_t *buf, size_t cap, size_t *got) {
    sock_ctx *c = (sock_ctx *)ctx;
    if (recv_all(c->s, buf, 5) != 0) return -1;
    size_t n = ((size_t)buf[3] << 8) | buf[4];
    if (5 + n > cap) return -1;
    if (recv_all(c->s, buf + 5, n) != 0) return -1;
    *got = 5 + n;
    return 0;
}

static int sock_write_all(void *ctx, const uint8_t *buf, size_t len) {
    sock_ctx *c = (sock_ctx *)ctx;
    size_t sent = 0;
    while (sent < len) {
        int n = send(c->s, (const char *)buf + sent, (int)(len - sent), 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

/* ---------------------------------------------------------------- main */

static void hexdump_short(const uint8_t *p, size_t n) {
    for (size_t i = 0; i < n && i < 40; i++) printf("%02x", p[i]);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("usage: tls13_probe <host> [port]\n");
        return 2;
    }
    const char *host = argv[1];
    const char *port = argc > 2 ? argv[2] : "443";

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed\n");
        return 2;
    }

    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0 || !res) {
        printf("resolve %s failed: %d\n", host, WSAGetLastError());
        WSACleanup();
        return 2;
    }

    SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == INVALID_SOCKET) {
        printf("socket failed\n");
        freeaddrinfo(res);
        WSACleanup();
        return 2;
    }

    /* A blocking connect to a dead host can hang for the TCP timeout; bound it. */
    u_long nonblock = 1;
    ioctlsocket(s, FIONBIO, &nonblock);
    int rc = connect(s, res->ai_addr, (int)res->ai_addrlen);
    if (rc != 0 && WSAGetLastError() != WSAEWOULDBLOCK) {
        printf("connect failed: %d\n", WSAGetLastError());
        closesocket(s);
        freeaddrinfo(res);
        WSACleanup();
        return 2;
    }
    if (rc != 0) {
        fd_set wr;
        FD_ZERO(&wr);
        FD_SET(s, &wr);
        struct timeval tv = {10, 0};
        if (select(0, NULL, &wr, NULL, &tv) <= 0) {
            printf("connect timed out\n");
            closesocket(s);
            freeaddrinfo(res);
            WSACleanup();
            return 2;
        }
        int err = 0;
        int elen = sizeof err;
        getsockopt(s, SOL_SOCKET, SO_ERROR, (char *)&err, &elen);
        if (err != 0) {
            printf("connect error: %d\n", err);
            closesocket(s);
            freeaddrinfo(res);
            WSACleanup();
            return 2;
        }
    }
    nonblock = 0;
    ioctlsocket(s, FIONBIO, &nonblock);

    freeaddrinfo(res);

    uint8_t random[32], priv[32];
    if (sler_random_bytes(random, sizeof random) != 0 || sler_random_bytes(priv, sizeof priv) != 0) {
        printf("random failed\n");
        closesocket(s);
        WSACleanup();
        return 2;
    }

    sock_ctx ctx = {s};
    sler_tls13_io io = {sock_read_record, sock_write_all, &ctx};
    sler_tls13_session sess;
    printf("connecting to %s:%s\n", host, port);
    int hr = sler_tls13_client_handshake(&io, host, random, priv, &sess);
    printf("handshake: %d\n", hr);
    if (hr != 0) {
        closesocket(s);
        WSACleanup();
        return 1;
    }
    printf("cipher suite: 0x%04x\n", sess.cipher_suite);

    sler_cert cert;
    if (sess.cert_der && sler_cert_parse(sess.cert_der, sess.cert_der_len, &cert) == 0) {
        char subject[256];
        size_t n = cert.subject_len < sizeof subject - 1 ? cert.subject_len : sizeof subject - 1;
        memcpy(subject, cert.subject, n);
        subject[n] = 0;
        printf("certificate subject (DER %zu bytes)\n", cert.subject_len);
        printf("  first bytes: ");
        hexdump_short(cert.subject, cert.subject_len);
        printf("\n  key: %s\n", cert.is_rsa ? "RSA" : (cert.is_ec ? "EC" : "unknown"));
    }

    /* Is this certificate for the host we dialled, and does its chain reach a trusted root?
     * The handshake proved possession of the key; these two questions are what make that key ours. */
    {
        const char *bundle = argc > 3 ? argv[3] : getenv("SLER_CA_BUNDLE");
        int host_ok = 0;
        if (sess.cert_der && sler_cert_parse(sess.cert_der, sess.cert_der_len, &cert) == 0)
            host_ok = sler_cert_matches_host(&cert, host);
        printf("hostname: %s\n", host_ok ? "certificate names this host" : "MISMATCH");

        printf("chain: %zu certificate(s) sent\n", sess.cert_count);
        if (bundle) {
            uint8_t *arena = NULL;
            size_t arena_len = 0, anchors_n = 0;
            sler_chain_cert anchors[400];
            if (sler_chain_load_pem(bundle, &arena, &arena_len, anchors, 400, &anchors_n) == 0) {
                sler_chain_cert chain[SLER_TLS13_MAX_CHAIN];
                for (size_t i = 0; i < sess.cert_count; i++) {
                    chain[i].der = sess.certs[i];
                    chain[i].len = sess.cert_lens[i];
                }
                char why[160];
                long long now = (long long)time(NULL);
                int vrc = sler_chain_verify(chain, sess.cert_count, anchors, anchors_n,
                                            (int64_t)now, why, sizeof why);
                printf("chain verification: %s (%s), %zu anchors\n", vrc == 0 ? "trusted" : "REFUSED",
                       why[0] ? why : "ok", anchors_n);
                free(arena);
            } else {
                printf("chain verification: bundle %s did not load\n", bundle);
            }
        } else {
            printf("chain verification: skipped (pass a PEM bundle as argv[3] or SLER_CA_BUNDLE)\n");
        }
    }

    /* One HTTP/1.1 request over the negotiated application keys. */
    char req[512];
    int req_len = snprintf(req, sizeof req,
                           "HEAD / HTTP/1.1\r\nHost: %s\r\nUser-Agent: slermes-tls13\r\n"
                           "Accept: */*\r\nConnection: close\r\n\r\n",
                           host);
    uint8_t sealed[1024];
    size_t sealed_len = 0;
    if (sler_tls13_seal_record_k(sess.cipher_suite, sess.client_key, sess.client_iv, 0, 23,
                                 (const uint8_t *)req, (size_t)req_len, sealed, sizeof sealed,
                                 &sealed_len) != 0) {
        printf("seal request failed\n");
        closesocket(s);
        WSACleanup();
        return 1;
    }
    if (sock_write_all(&ctx, sealed, sealed_len) != 0) {
        printf("send failed\n");
        closesocket(s);
        WSACleanup();
        return 1;
    }

    /* Read records until application data arrives; NewSessionTicket rides in a handshake record. */
    uint64_t seq = 0;
    for (int i = 0; i < 8; i++) {
        uint8_t rec[18432];
        size_t rec_len = 0;
        if (sock_read_record(&ctx, rec, sizeof rec, &rec_len) != 0) {
            printf("read failed after %d records\n", i);
            break;
        }
        uint8_t type = 0;
        uint8_t body[18432];
        size_t body_len = 0;
        if (sler_tls13_open_record_k(sess.cipher_suite, sess.server_key, sess.server_iv, seq++, rec,
                                     rec_len, &type, body, sizeof body, &body_len) != 0) {
            printf("record %d did not authenticate\n", i);
            break;
        }
        printf("record %d: inner type %u, %zu bytes\n", i, type, body_len);
        if (type == 21) {
            printf("  alert level %u description %u\n", body[0], body[1]);
            break;
        }
        if (type == 23 && body_len) {
            printf("--- response ---\n%.*s\n--- end ---\n", (int)(body_len > 400 ? 400 : body_len),
                   (const char *)body);
            break;
        }
    }

    closesocket(s);
    WSACleanup();
    return 0;
}
