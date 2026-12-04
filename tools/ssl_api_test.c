/* ssl_api_test: drive the SSL_* implementation the way the rest of the tree does.
 *
 * Two modes, because the tree uses both and they exercise different code paths:
 *   blocking     -- what lib/libhttp does: connect, then SSL_connect returns 1 or fails
 *   non-blocking -- what lib/libasync does: SSL_connect returns WANT_READ/WANT_WRITE and is retried
 *
 * The trust store is the Windows ROOT store unless SLER_CA_BUNDLE names a PEM file, so a pass here is
 * a real certificate verification, not a skip.
 *
 * Usage: ssl_api_test <host>... [--nonblock]
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

typedef struct ssl_st SSL;
typedef struct ssl_ctx_st SSL_CTX;

extern SSL_CTX *SSL_CTX_new(const void *method);
extern void SSL_CTX_free(SSL_CTX *ctx);
extern const void *TLS_client_method(void);
extern int SSL_CTX_set_default_verify_paths(SSL_CTX *ctx);
extern int SSL_CTX_load_verify_locations(SSL_CTX *ctx, const char *file, const char *path);
extern void SSL_CTX_set_verify(SSL_CTX *ctx, int mode, void *cb);
extern SSL *SSL_new(SSL_CTX *ctx);
extern void SSL_free(SSL *ssl);
extern int SSL_set_fd(SSL *ssl, int fd);
extern long SSL_ctrl(SSL *ssl, int cmd, long larg, void *parg);
extern int SSL_connect(SSL *ssl);
extern int SSL_read(SSL *ssl, void *buf, int len);
extern int SSL_write(SSL *ssl, const void *buf, int len);
extern int SSL_shutdown(SSL *ssl);
extern int SSL_get_error(const SSL *ssl, int ret);
extern const char *sler_ssl_error_text(const SSL *ssl);

#define SSL_CTRL_SET_TLSEXT_HOSTNAME 55
#define SSL_ERROR_NONE 0
#define SSL_ERROR_WANT_READ 2
#define SSL_ERROR_WANT_WRITE 3
#define SSL_ERROR_ZERO_RETURN 6

static int tcp_connect(const char *host, int port) {
    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    char portstr[16];
    snprintf(portstr, sizeof portstr, "%d", port);
    if (getaddrinfo(host, portstr, &hints, &res) != 0) return -1;
    int fd = -1;
    for (struct addrinfo *p = res; p; p = p->ai_next) {
        fd = (int)socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, p->ai_addr, (int)p->ai_addrlen) == 0) break;
#ifdef _WIN32
        closesocket(fd);
#else
        close(fd);
#endif
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

static void set_nonblock(int fd, int on) {
#ifdef _WIN32
    u_long v = (u_long)on;
    ioctlsocket(fd, FIONBIO, &v);
#else
    (void)fd;
    (void)on;
#endif
}

static int wait_fd(int fd, int want_write) {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(fd, &set);
    struct timeval tv = {15, 0};
    return select(fd + 1, want_write ? NULL : &set, want_write ? &set : NULL, NULL, &tv);
}

int main(int argc, char **argv) {
    int nonblock = 0;
    int nhosts = 0;
    const char *hosts[32];

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--nonblock") == 0) nonblock = 1;
        else if (nhosts < 32) hosts[nhosts++] = argv[i];
    }
    if (!nhosts) {
        printf("usage: ssl_api_test <host>... [--nonblock]\n");
        return 2;
    }

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    const char *bundle = getenv("SLER_CA_BUNDLE");
    int failures = 0;

    for (int h = 0; h < nhosts; h++) {
        const char *host = hosts[h];
        int fd = tcp_connect(host, 443);
        if (fd < 0) {
            printf("FAIL %s: tcp connect\n", host);
            failures++;
            continue;
        }

        SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
        if (bundle) SSL_CTX_load_verify_locations(ctx, bundle, NULL);
        else SSL_CTX_set_default_verify_paths(ctx);

        SSL *ssl = SSL_new(ctx);
        SSL_set_fd(ssl, fd);
        SSL_ctrl(ssl, SSL_CTRL_SET_TLSEXT_HOSTNAME, 0, (void *)host);

        if (nonblock) set_nonblock(fd, 1);

        int calls = 0, connected = 0, wants = 0;
        for (int i = 0; i < 500 && !connected; i++) {
            int rc = SSL_connect(ssl);
            calls++;
            if (rc == 1) { connected = 1; break; }
            int e = SSL_get_error(ssl, rc);
            if (e == SSL_ERROR_WANT_READ || e == SSL_ERROR_WANT_WRITE) {
                wants++;
                if (wait_fd(fd, e == SSL_ERROR_WANT_WRITE) <= 0) break;
                continue;
            }
            break;
        }

        if (!connected) {
            printf("FAIL %s: handshake (calls %d, wants %d): %s\n", host, calls, wants,
                   sler_ssl_error_text(ssl));
            failures++;
            SSL_free(ssl);
            SSL_CTX_free(ctx);
#ifdef _WIN32
            closesocket(fd);
#else
            close(fd);
#endif
            continue;
        }

        char req[512];
        int req_len = snprintf(req, sizeof req,
                               "HEAD / HTTP/1.1\r\nHost: %s\r\nUser-Agent: slermes-ssl-api\r\n"
                               "Accept: */*\r\nConnection: close\r\n\r\n",
                               host);
        int wrote = SSL_write(ssl, req, req_len);
        if (wrote != req_len) {
            printf("FAIL %s: write returned %d of %d\n", host, wrote, req_len);
            failures++;
        } else {
            char buf[8192];
            size_t total = 0;
            int eof = 0;
            for (int i = 0; i < 200; i++) {
                int n = SSL_read(ssl, buf, (int)sizeof buf);
                if (n > 0) { total += (size_t)n; continue; }
                int e = SSL_get_error(ssl, n);
                if (e == SSL_ERROR_WANT_READ || e == SSL_ERROR_WANT_WRITE) {
                    if (wait_fd(fd, e == SSL_ERROR_WANT_WRITE) <= 0) break;
                    continue;
                }
                eof = 1;
                break;
            }
            char line[128] = "";
            (void)eof;
            if (total) {
                /* First line of the response, for a human-readable verdict. */
                size_t k = 0;
                while (k < total && k < sizeof buf - 1 && buf[k] != '\r' && buf[k] != '\n') k++;
                size_t n = k < sizeof line - 1 ? k : sizeof line - 1;
                memcpy(line, buf, n);
                line[n] = 0;
            }
            printf("%s %s: handshake ok (calls %d, wants %d), %zu bytes, %s\n",
                   total ? "PASS" : "FAIL", host, calls, wants, total, line);
            if (!total) failures++;
        }

        SSL_shutdown(ssl);
        SSL_free(ssl);
        SSL_CTX_free(ctx);
#ifdef _WIN32
        closesocket(fd);
#else
        close(fd);
#endif
    }

#ifdef _WIN32
    WSACleanup();
#endif
    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
