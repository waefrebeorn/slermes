/* async_http_probe: fetch HTTPS through libasync's transport, whose socket is non-blocking.
 *
 * This is the path that makes the SSL_* shim's resumability matter: async_http drives the event loop
 * and treats SSL_ERROR_WANT_READ/WANT_WRITE as "try again later". A blocking-only implementation would
 * pass every other test in the tree and quietly stall here.
 *
 * Usage: async_http_probe <https-url>...
 */
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h>
#endif

#include "async_runtime.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("usage: async_http_probe <https-url>...\n");
        return 2;
    }
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    async_http_client_t *c = async_http_client_new(20000);
    if (!c) {
        printf("FAIL async_http_client_new\n");
        return 1;
    }

    int failures = 0;
    for (int i = 1; i < argc; i++) {
        async_http_result_t *r = async_http_get(c, argv[i]);
        if (!r) {
            printf("FAIL %s: no result\n", argv[i]);
            failures++;
            continue;
        }
        if (r->err && r->err[0]) {
            printf("FAIL %s: %s\n", argv[i], r->err);
            failures++;
        } else {
            size_t n = r->len;
            printf("PASS %s: status %d, %zu bytes\n", argv[i], r->code, n);
            if (r->code <= 0) failures++;
        }
        async_http_result_free(r);
    }
    async_http_client_free(c);
    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
