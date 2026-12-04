/* http_tls_probe: fetch an HTTPS URL through libhttp, which is the real consumer of the SSL_* API.
 *
 * The point is not the response body; it is that libhttp's own code path -- SSL_CTX_new,
 * SSL_CTX_set_default_verify_paths, SSL_new, SSL_set_fd, SSL_set_tlsext_host_name, SSL_connect,
 * SSL_write, SSL_read, SSL_get_error, SSL_free -- runs against the in-tree client with no OpenSSL
 * DLL behind it.
 *
 * Usage: http_tls_probe <https-url>...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#endif

#include "http.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("usage: http_tls_probe <https-url>...\n");
        return 2;
    }

    int failures = 0;
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    http_t *h = http_new(20);
    if (!h) {
        printf("FAIL http_new\n");
        return 1;
    }

    for (int i = 1; i < argc; i++) {
        http_resp_t *r = http_get(h, argv[i], NULL);
        if (!r) {
            printf("FAIL %s: no response\n", argv[i]);
            failures++;
            continue;
        }
        const char *p = r->body ? r->body : "";
        int hash = 0;
        for (const char *c = p; *c && c < p + 4096; c++) hash = (hash * 31 + (unsigned char)*c) & 0x7fffffff;
        printf("%s %s: status %d, %zu bytes, body hash %d\n", r->status > 0 ? "PASS" : "FAIL", argv[i],
               r->status, r->body_len, hash);
        if (r->status <= 0) failures++;
        http_resp_free(r);
    }
    http_free(h);
    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
