/* ssl_bundle_test: does SSL_CTX_load_verify_locations tell the truth about a bundle?
 *
 * The shim used to store the path and return 1 without opening the file, which made every check built on
 * top of it -- including the agent's CA bundle guard -- meaningless. OpenSSL returns 0 when a file
 * cannot be read or holds no certificates, and so must this.
 *
 * Usage: ssl_bundle_test <good.pem> <bad.pem>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct ssl_ctx_st SSL_CTX;

extern SSL_CTX *SSL_CTX_new(const void *method);
extern void SSL_CTX_free(SSL_CTX *ctx);
extern const void *TLS_client_method(void);
extern int SSL_CTX_load_verify_locations(SSL_CTX *ctx, const char *file, const char *path);
extern int sler_ssl_ctx_anchor_count(const SSL_CTX *ctx);

static int failures;

static void check(const char *name, int ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) failures++;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        printf("usage: ssl_bundle_test <good.pem> <bad.pem>\n");
        return 2;
    }

    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        printf("FAIL SSL_CTX_new\n");
        return 1;
    }

    int rc = SSL_CTX_load_verify_locations(ctx, argv[1], NULL);
    int n = sler_ssl_ctx_anchor_count(ctx);
    check("a real bundle loads and reports anchors", rc == 1 && n > 0);
    printf("     %s: %d anchors\n", argv[1], n);
    SSL_CTX_free(ctx);

    ctx = SSL_CTX_new(TLS_client_method());
    rc = SSL_CTX_load_verify_locations(ctx, argv[2], NULL);
    n = sler_ssl_ctx_anchor_count(ctx);
    check("a file with no certificates is refused", rc == 0 && n == 0);

    int rc2 = SSL_CTX_load_verify_locations(ctx, "C:/definitely/not/here.pem", NULL);
    check("a missing file is refused", rc2 == 0);
    SSL_CTX_free(ctx);

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
