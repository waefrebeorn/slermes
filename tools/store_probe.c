/* store_probe: what is actually in the Windows ROOT store, and what does a chain ask for?
 *
 * Certificate names are DER, so this prints the printable runs inside each subject/issuer -- enough to
 * see whether "DigiCert Global Root G2" is present, and whether the certificate parses at all.
 *
 * Usage: store_probe [chain.pem]
 */
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sler_chain.h"
#include "sler_x509.h"

extern size_t sler_ca_load_system_roots(sler_chain_cert *out, size_t max, void **owner);

static void printable(const uint8_t *der, size_t len, char *out, size_t cap) {
    size_t o = 0;
    int in_run = 0;
    for (size_t i = 0; i < len && o + 2 < cap; i++) {
        unsigned char c = der[i];
        if (c >= 32 && c < 127) {
            out[o++] = (char)c;
            in_run = 1;
        } else if (in_run && o + 2 < cap) {
            out[o++] = ' ';
            in_run = 0;
        }
    }
    out[o] = 0;
}

int main(int argc, char **argv) {
    sler_chain_cert roots[600];
    void *owner = NULL;
    size_t n = sler_ca_load_system_roots(roots, 600, &owner);
    printf("ROOT store: %zu certificates\n", n);

    size_t parse_fail = 0, rsa = 0, ec = 0;
    for (size_t i = 0; i < n; i++) {
        sler_cert c;
        if (sler_cert_parse(roots[i].der, roots[i].len, &c) != 0) {
            parse_fail++;
            printf("  [%zu] PARSE FAIL (%zu bytes)\n", i, roots[i].len);
            continue;
        }
        if (c.is_rsa) rsa++;
        if (c.is_ec) ec++;
        if (getenv("STORE_LIST")) {
            char subj[256];
            printable(c.subject, c.subject_len, subj, sizeof subj);
            printf("  root: %s\n", subj);
        }
    }
    printf("parsed: %zu RSA, %zu EC, %zu failures\n", rsa, ec, parse_fail);

    if (argc > 1) {
        uint8_t *arena = NULL;
        size_t arena_len = 0, cn = 0;
        sler_chain_cert chain[8];
        if (sler_chain_load_pem(argv[1], &arena, &arena_len, chain, 8, &cn) != 0) {
            printf("cannot load %s\n", argv[1]);
            return 1;
        }
        for (size_t i = 0; i < cn; i++) {
            sler_cert c;
            char subj[256], issu[256];
            if (sler_cert_parse(chain[i].der, chain[i].len, &c) != 0) {
                printf("chain[%zu] PARSE FAIL\n", i);
                continue;
            }
            printable(c.subject, c.subject_len, subj, sizeof subj);
            printable(c.issuer, c.issuer_len, issu, sizeof issu);
            printf("chain[%zu] %s  <-  %s\n", i, subj, issu);

            /* Is this issuer's name present among the roots? Name equality is by DER, but a printable
             * comparison shows which certificate to look for. */
            char root_subj[256];
            int found = 0;
            for (size_t r = 0; r < n && !found; r++) {
                sler_cert rc;
                if (sler_cert_parse(roots[r].der, roots[r].len, &rc) != 0) continue;
                if (rc.subject_len == c.issuer_len &&
                    memcmp(rc.subject, c.issuer, rc.subject_len) == 0) {
                    printable(rc.subject, rc.subject_len, root_subj, sizeof root_subj);
                    printf("        ^ anchor present in store: %s\n", root_subj);
                    found = 1;
                }
            }
            if (!found) {
                char want[256];
                printable(c.issuer, c.issuer_len, want, sizeof want);
                printf("        ^ NO anchor with this exact name: %s\n", want);
                /* What does the store have that looks similar? */
                for (size_t r = 0; r < n; r++) {
                    sler_cert rc;
                    if (sler_cert_parse(roots[r].der, roots[r].len, &rc) != 0) continue;
                    char rs[256];
                    printable(rc.subject, rc.subject_len, rs, sizeof rs);
                    if (strstr(rs, "Root") && strstr(want, "Root")) {
                        /* print candidates sharing the last printable token */
                        const char *tok = strrchr(want, ' ');
                        if (tok && strstr(rs, tok + 1)) printf("          candidate: %s\n", rs);
                    }
                }
            }
        }
        free(arena);
    }

    free(owner);
    return 0;
}
