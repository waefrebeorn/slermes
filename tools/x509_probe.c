/* Parse a PEM bundle and verify each root's self-signature.
 *
 * A CA bundle is a corpus of certificates that were produced by many different issuers over twenty
 * years, so it exercises the parser far harder than a handful of hand-made cases: v1 and v3, short
 * and long serials, SHA-1 and SHA-256 signatures, 2048- and 4096-bit keys, name encodings that are
 * not UTF-8.
 *
 * A root is self-issued and self-signed, so its own public key must verify its own signature. That
 * is a closed test: no trust store, no clock, no network.
 *
 * Usage: x509_probe <bundle.pem>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sler_b64.h"
#include "sler_x509.h"

static int failures;

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: x509_probe <bundle.pem>\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 2;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *pem = malloc((size_t)size + 1);
    if (!pem) return 2;
    size_t got = fread(pem, 1, (size_t)size, f);
    pem[got] = 0;
    fclose(f);

    int parsed = 0, self_issued = 0, verified = 0, unmapped_alg = 0;
    int verified_rsa = 0, verified_ec = 0, unsupported = 0;
    const char *cursor = pem;

    for (;;) {
        const char *begin = strstr(cursor, "-----BEGIN CERTIFICATE-----");
        if (!begin) break;
        const char *end = strstr(begin, "-----END CERTIFICATE-----");
        if (!end) break;

        size_t block_len = (size_t)(end - begin) + strlen("-----END CERTIFICATE-----");
        char *block = malloc(block_len + 1);
        memcpy(block, begin, block_len);
        block[block_len] = 0;

        uint8_t *der = NULL;
        size_t der_len = 0;
        if (sler_pem_extract(block, "CERTIFICATE", &der, &der_len) != 0) {
            printf("FAIL pem block does not decode\n");
            failures++;
            free(block);
            cursor = end + strlen("-----END CERTIFICATE-----");
            continue;
        }
        free(block);

        sler_cert cert;
        if (sler_cert_parse(der, der_len, &cert) != 0) {
            printf("FAIL parse (%zu bytes)\n", der_len);
            failures++;
            free(der);
            cursor = end + strlen("-----END CERTIFICATE-----");
            continue;
        }
        parsed++;
        if (!cert.sig_alg) {
            unmapped_alg++;
        }
        if (sler_cert_is_self_issued(&cert)) {
            self_issued++;
            int ok = sler_cert_verify_self(&cert);
            if (ok == 1) {
                verified++;
                if (cert.is_rsa) verified_rsa++;
                else verified_ec++;
            } else if (ok < 0) {
                unsupported++;
                printf("SKIP unsupported: alg=%s key=%s curve=%s len=%zu\n",
                       cert.sig_alg ? cert.sig_alg : "(none)",
                       cert.is_rsa ? "rsa" : (cert.is_ec ? "ec" : "other"),
                       cert.ec_curve_oid, cert.raw_len);
            } else {
                printf("FAIL self-signature did not verify: alg=%s key=%s curve=%s\n",
                       cert.sig_alg ? cert.sig_alg : "(none)",
                       cert.is_rsa ? "rsa" : (cert.is_ec ? "ec" : "other"),
                       cert.ec_curve_oid);
                failures++;
            }
        }
        free(der);
        cursor = end + strlen("-----END CERTIFICATE-----");
    }

    printf("parsed=%d self_issued=%d verified=%d (rsa=%d ec=%d) unsupported=%d unmapped_sig_alg=%d failures=%d\n",
           parsed, self_issued, verified, verified_rsa, verified_ec, unsupported, unmapped_alg, failures);
    free(pem);
    return failures ? 1 : 0;
}
