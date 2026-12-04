/* Sign with our RSA and let a reference implementation judge it.
 *
 * Usage: rs256_probe <key.pem> <message>
 * Prints the signature as hex. The oracle is external on purpose -- PKCS#1 v1.5 is deterministic, so
 * an independent signer must produce the same bytes for the same key and message, and any difference
 * is a real defect rather than a stylistic one.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sler_rsa.h"

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: rs256_probe <key.pem> <message>\n");
        return 2;
    }

    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 2;
    }
    static char pem[65536];
    size_t n = fread(pem, 1, sizeof pem - 1, f);
    pem[n] = 0;
    fclose(f);

    uint8_t sig[512];
    size_t sig_len = sizeof sig;
    if (sler_rs256_sign(pem, (const uint8_t *)argv[2], strlen(argv[2]), sig, &sig_len) != 0) {
        printf("SIGN_FAILED\n");
        return 1;
    }
    for (size_t i = 0; i < sig_len; i++) printf("%02x", sig[i]);
    printf("\nlen=%zu\n", sig_len);
    return 0;
}
