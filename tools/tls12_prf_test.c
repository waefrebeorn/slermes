/* tls12_prf_test: the TLS 1.2 PRF against vectors computed independently.
 *
 * Vectors were derived with a separate P_SHA256 implementation (Python's hmac/hashlib) so this is a
 * cross-check between two independent codes, not a snapshot of this one's output. The second case is
 * the shape that actually gets used -- 88 bytes of key block for ChaCha20-Poly1305 -- because a PRF
 * that is right for 48 bytes and wrong at the first block boundary would still pass the first test.
 */
#include <stdio.h>
#include <string.h>

#include "sler_tls12.h"

static int failures;

static void hex_to(const char *hex, uint8_t *out, size_t len) {
    for (size_t i = 0; i < len; i++) {
        unsigned v;
        sscanf(hex + 2 * i, "%2x", &v);
        out[i] = (uint8_t)v;
    }
}

static void check(const char *what, const uint8_t *got, const uint8_t *want, size_t len) {
    int ok = memcmp(got, want, len) == 0;
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) {
        printf("   got  ");
        for (size_t i = 0; i < len; i++) printf("%02x", got[i]);
        printf("\n   want ");
        for (size_t i = 0; i < len; i++) printf("%02x", want[i]);
        printf("\n");
        failures++;
    }
}

int main(void) {
    uint8_t secret[32], seed[64], out[88], want[88];

    for (int i = 0; i < 32; i++) secret[i] = (uint8_t)i;
    for (int i = 0; i < 64; i++) seed[i] = (uint8_t)(100 + i);

    /* P_SHA256(secret, "master secret" || seed) truncated to 48: a master secret. */
    uint8_t master[48];
    if (sler_tls12_prf(secret, sizeof secret, "master secret", seed, sizeof seed, master, 48) != 0) {
        printf("FAIL prf returned an error\n");
        return 1;
    }
    hex_to("41f2c17d7ea2f86bbca9b423c98e657fce4e6a3fcfcf2f87820df9735464f378"
           "50b1b365cd67e7a6350a0b0fbe917528", want, 48);
    check("master secret (48 bytes)", master, want, 48);

    /* Key block for a 32-byte-key, 12-byte-IV suite: 88 bytes across three hash blocks. */
    uint8_t kseed[64];
    for (int i = 0; i < 64; i++) kseed[i] = (uint8_t)i;
    if (sler_tls12_prf(master, 48, "key expansion", kseed, sizeof kseed, out, sizeof out) != 0) {
        printf("FAIL prf returned an error on the key block\n");
        return 1;
    }
    hex_to("209dcbaec72c39e6320bc6b417ea64be9dbfe7076eabe0939eec53bd930199ff"
           "c43825e450849ce7a245b2037c68bfa9d220bb48af626705e9ee3a7ce41d3ce4"
           "ac68c6507dc1813173d6368d7b6a0dd517816dc161949f48", want, 88);
    check("key block (88 bytes, crosses a block boundary)", out, want, 88);

    /* A one-byte request is legal and must not touch more than the first block. */
    uint8_t one;
    if (sler_tls12_prf(secret, sizeof secret, "client finished", seed, 32, &one, 1) == 0)
        printf("PASS short output accepted\n");
    else {
        printf("FAIL short output refused\n");
        failures++;
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
