/* tls12_probe: a real TLS 1.2 session against a real server, then a real HTTP request over it.
 *
 * The handshake alone is not proof: a client can complete a handshake with itself-consistent keys and
 * still be unable to exchange a byte with the peer. This sends "GET <path> HTTP/1.1" through the
 * negotiated record layer and prints the status line that comes back, so the keys are demonstrated.
 *
 * Usage: tls12_probe <host> [path]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <winsock2.h>
#include <ws2tcpip.h>

#include "sler_rand.h"
#include "sler_tls12.h"

#pragma comment(lib, "ws2_32.lib")

typedef struct {
    SOCKET s;
    size_t records_read;
} conn_t;

static int io_read_record(void *ctx, uint8_t *buf, size_t cap, size_t *got) {
    conn_t *c = ctx;
    size_t need = 5, have = 0;
    while (have < need) {
        int n = recv(c->s, (char *)buf + have, (int)(need - have), 0);
        if (n <= 0) return -1;
        have += (size_t)n;
        if (have == 5) {
            size_t body = ((size_t)buf[3] << 8) | buf[4];
            if (5 + body > cap) return -1;
            need = 5 + body;
        }
    }
    *got = need;
    c->records_read++;
    return 0;
}

static int io_write_all(void *ctx, const uint8_t *buf, size_t len) {
    conn_t *c = ctx;
    size_t sent = 0;
    while (sent < len) {
        int n = send(c->s, (const char *)buf + sent, (int)(len - sent), 0);
        if (n <= 0) return -1;
        sent += (size_t)n;
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("usage: tls12_probe <host> [path]\n");
        return 2;
    }
    const char *host = argv[1];
    const char *path = argc > 2 ? argv[2] : "/";
    const char *port = argc > 3 ? argv[3] : "443";   /* a local s_server makes a good oracle */

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("FAIL WSAStartup\n");
        return 1;
    }

    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;          /* keep it to one stack: the probe is about TLS, not routing */
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0 || !res) {
        printf("FAIL resolve %s\n", host);
        return 1;
    }

    SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == INVALID_SOCKET) {
        printf("FAIL socket\n");
        freeaddrinfo(res);
        return 1;
    }
    if (connect(s, res->ai_addr, (int)res->ai_addrlen) != 0) {
        printf("FAIL connect %s: %d\n", host, WSAGetLastError());
        freeaddrinfo(res);
        closesocket(s);
        return 1;
    }
    freeaddrinfo(res);

    conn_t c = { s, 0 };
    sler_tls12_io io = { io_read_record, io_write_all, &c };

    uint8_t random[32], priv[32];
    sler_random_bytes(random, sizeof random);
    sler_random_bytes(priv, sizeof priv);

    printf("connecting %s:%s\n", host, port);
    sler_tls12_session sess;
    int rc = sler_tls12_client_handshake(&io, host, random, priv, &sess);
    printf("%s handshake %s (rc %d, suite 0x%04x, %zu cert(s), %s)\n",
           rc == 0 ? "PASS" : "FAIL", host, rc, sess.suite, sess.cert_count,
           sess.is_chacha ? "chacha20-poly1305" : "aes-128-gcm");
    if (rc != 0) {
        closesocket(s);
        WSACleanup();
        return 1;
    }

    /* Request over the negotiated keys. */
    char req[1024];
    int req_len = snprintf(req, sizeof req,
                           "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: slermes-tls12\r\n"
                           "Accept: application/json\r\nConnection: close\r\n\r\n",
                           path, host);
    uint8_t rec[18432], pt[18432];
    sler_tls12_rw cw, cr;
    sler_tls12_rw_init(&cw, &sess, 1);
    sler_tls12_rw_init(&cr, &sess, 0);

    size_t n = sler_tls12_seal(&cw, 23, (const uint8_t *)req, (size_t)req_len, rec);
    if (io.write_all(io.ctx, rec, n) != 0) {
        printf("FAIL send request\n");
        closesocket(s);
        WSACleanup();
        return 1;
    }

    /* Read until close or a full body; print the status line and byte counts. */
    size_t total = 0;
    int got_status = 0, records = 0;
    for (int guard = 0; guard < 512; guard++) {
        size_t rl = 0;
        if (io.read_record(io.ctx, rec, sizeof rec, &rl) != 0) break;
        records++;
        if (rec[0] == 20) continue;      /* ChangeCipherSpec is the last plaintext record */
        /* Everything after CCS is encrypted, alerts and handshake messages included. Skipping a
         * record without decrypting it leaves the sequence number behind and every later tag check
         * fails -- which reads as a broken cipher rather than a skipped record. */
        size_t pl = 0;
        printf("     rec type %u len %zu at server seq %llu\n", rec[0], rl,
               (unsigned long long)cr.seq);
        if (sler_tls12_open(&cr, rec, rl, pt, &pl) != 0) {
            printf("FAIL record tag verification (type %u, %zu bytes)\n", rec[0], rl);
            closesocket(s);
            WSACleanup();
            return 1;
        }
        if (rec[0] == 21) {
            printf("     close/alert (level %u desc %u)\n", pl > 1 ? pt[0] : 0, pl > 1 ? pt[1] : 0);
            break;
        }
        if (rec[0] != 23) continue;      /* decrypted and counted, but not application data */
        if (!got_status && pl > 12) {
            size_t show = pl < 80 ? pl : 80;
            printf("     status line: ");
            for (size_t i = 0; i < show && pt[i] != '\r'; i++) putchar(pt[i]);
            putchar('\n');
            got_status = 1;
        }
        total += pl;
    }

    printf("%s %s%s -> %zu bytes in %d record(s)\n", got_status ? "PASS" : "FAIL", host, path, total, records);
    closesocket(s);
    WSACleanup();
    return got_status ? 0 : 1;
}
