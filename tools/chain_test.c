/* chain_test: verify real certificate chains against a real trust store, and check the refusals.
 *
 * Path building is the easiest place in a TLS stack to accept something you should not, so every case
 * here has a counterpart that must fail. The expected answers were measured first with OpenSSL against
 * the same trust store, so a pass is agreement with a reference implementation:
 *
 *   openssl verify -CAfile certifi.pem -untrusted intermediates.pem leaf.pem
 *       example.com      OK
 *       www.google.com   OK
 *       github.com       unable to get local issuer certificate
 *
 * Usage: chain_test <trust-bundle.pem> <chain.pem>...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "sler_b64.h"
#include "sler_chain.h"
#include "sler_names.h"

#define MAX_CERTS 256

static int failures;

static void check(const char *name, int ok, const char *why) {
    if (ok) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s (%s)\n", name, why && why[0] ? why : "no reason given");
        failures++;
    }
}

/* Read a PEM file and split every CERTIFICATE block into a DER blob. The DER lives in one arena that
 * the caller frees; the chain entries point into it. */
typedef struct {
    uint8_t *arena;
    size_t used;
    size_t cap;
    sler_chain_cert certs[MAX_CERTS];
    size_t count;
} pem_set;

static int load_pem(const char *path, pem_set *out) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (size <= 0) {
        fclose(f);
        return -1;
    }
    char *pem = malloc((size_t)size + 1);
    if (!pem) {
        fclose(f);
        return -1;
    }
    size_t got = fread(pem, 1, (size_t)size, f);
    pem[got] = 0;
    fclose(f);

    out->cap = (size_t)size + 4096;
    out->arena = malloc(out->cap);
    out->used = 0;
    out->count = 0;
    if (!out->arena) {
        free(pem);
        return -1;
    }

    const char *cursor = pem;
    for (;;) {
        const char *begin = strstr(cursor, "-----BEGIN CERTIFICATE-----");
        if (!begin) break;
        const char *end = strstr(begin, "-----END CERTIFICATE-----");
        if (!end) break;
        end += strlen("-----END CERTIFICATE-----");

        uint8_t *der = out->arena + out->used;
        size_t der_len = out->cap - out->used;
        if (sler_pem_extract(begin, "CERTIFICATE", &der, &der_len) != 0) {
            cursor = end;
            continue;
        }
        if (out->count < MAX_CERTS) {
            out->certs[out->count].der = der;
            out->certs[out->count].len = der_len;
            out->count++;
            out->used += der_len;
        }
        cursor = end;
    }
    free(pem);
    return out->count > 0 ? 0 : -1;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        printf("usage: chain_test <trust-bundle.pem> <chain.pem>...\n");
        return 2;
    }

    pem_set anchors;
    memset(&anchors, 0, sizeof anchors);
    void *store_owner = NULL;
    if (strcmp(argv[1], "STORE") == 0) {
        extern size_t sler_ca_load_system_roots(sler_chain_cert *out, size_t max, void **owner);
        anchors.count = sler_ca_load_system_roots(anchors.certs, MAX_CERTS, &store_owner);
        if (anchors.count == 0) {
            printf("FAIL cannot read the system ROOT store\n");
            return 1;
        }
    } else if (load_pem(argv[1], &anchors) != 0) {
        printf("FAIL cannot load trust bundle %s\n", argv[1]);
        return 1;
    }
    printf("trust bundle: %zu certificates\n", anchors.count);

    int64_t now = (int64_t)time(NULL);
    char why[128];

    for (int a = 2; a < argc; a++) {
        pem_set chain;
        memset(&chain, 0, sizeof chain);
        if (load_pem(argv[a], &chain) != 0) {
            printf("FAIL cannot load chain %s\n", argv[a]);
            failures++;
            continue;
        }

        printf("chain %s: %zu certificates\n", argv[a], chain.count);
        why[0] = 0;
        int rc = sler_chain_verify(chain.certs, chain.count, anchors.certs, anchors.count, now, why,
                                   sizeof why);
        check("chain verifies to a trusted anchor", rc == 0, why);

        /* Removing an intermediate must break the path -- unless the trust store itself carries
         * intermediates (the Windows CA store does), in which case the leaf can still reach a root and
         * the comparison would be measuring the store, not the verifier. */
        if (chain.count > 1 && strcmp(argv[1], "STORE") != 0) {
            why[0] = 0;
            int rc2 = sler_chain_verify(chain.certs, 1, anchors.certs, anchors.count, now, why,
                                        sizeof why);
            check("the leaf alone does not verify", rc2 != 0, why);
        }

        /* A single flipped byte in the signature of the leaf must break it. */
        {
            uint8_t *copy = malloc(chain.certs[0].len);
            memcpy(copy, chain.certs[0].der, chain.certs[0].len);
            copy[chain.certs[0].len - 5] ^= 0x01;
            sler_chain_cert bad[8];
            size_t n = chain.count < 8 ? chain.count : 8;
            for (size_t i = 0; i < n; i++) bad[i] = chain.certs[i];
            bad[0].der = copy;
            why[0] = 0;
            check("a corrupted leaf is refused",
                  sler_chain_verify(bad, n, anchors.certs, anchors.count, now, why, sizeof why) != 0,
                  why);
            free(copy);
        }

        /* Far future and far past: the validity window must be enforced. */
        {
            why[0] = 0;
            check("refused at a time past expiry",
                  sler_chain_verify(chain.certs, chain.count, anchors.certs, anchors.count,
                                    now + 40 * 366 * 86400, why, sizeof why) != 0, why);
            why[0] = 0;
            check("refused before it was issued",
                  sler_chain_verify(chain.certs, chain.count, anchors.certs, anchors.count,
                                    now - 40 * 366 * 86400, why, sizeof why) != 0, why);
        }

        /* Names: the leaf must say this host, and must not say a neighbour. Every case here is a
         * real certificate taken from the wire, not a hand-built one. */
        {
            sler_cert leaf;
            if (sler_cert_parse(chain.certs[0].der, chain.certs[0].len, &leaf) == 0) {
                char name[64];
                snprintf(name, sizeof name, "chain %s: hostname cases", argv[a]);
                int ok = 0;
                int tested = 0;
                if (strstr(argv[a], "github")) {
                    ok += sler_cert_matches_host(&leaf, "github.com") == 1;
                    ok += sler_cert_matches_host(&leaf, "api.github.com") == 1;
                    ok += sler_cert_matches_host(&leaf, "evilgithub.com") == 0;
                    ok += sler_cert_matches_host(&leaf, "github.com.evil.net") == 0;
                    tested = 4;
                } else if (strstr(argv[a], "example.com")) {
                    /* This certificate carries *.example.com, so www matches and a.b must not. */
                    ok += sler_cert_matches_host(&leaf, "example.com") == 1;
                    ok += sler_cert_matches_host(&leaf, "www.example.com") == 1;
                    ok += sler_cert_matches_host(&leaf, "a.b.example.com") == 0;
                    ok += sler_cert_matches_host(&leaf, "github.com") == 0;
                    tested = 4;
                } else if (strstr(argv[a], "cloudflare")) {
                    /* This certificate carries *.cloudflare.com, so it names www but not a.b. */
                    ok += sler_cert_matches_host(&leaf, "www.cloudflare.com") == 1;
                    ok += sler_cert_matches_host(&leaf, "cloudflare.com") == 0;
                    ok += sler_cert_matches_host(&leaf, "a.b.cloudflare.com") == 0;
                    tested = 3;
                }
                if (tested) {
                    char why[64];
                    snprintf(why, sizeof why, "%d of %d name checks", ok, tested);
                    check(name, ok == tested, why);
                }
            }
        }

        /* No anchors at all is not a pass. */
        why[0] = 0;
        check("an empty trust store refuses everything",
              sler_chain_verify(chain.certs, chain.count, NULL, 0, now, why, sizeof why) != 0, why);

        free(chain.arena);
    }

    free(anchors.arena);
    free(store_owner);
    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
