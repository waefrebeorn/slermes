/* hmac384_test: sler_hmac_sha384 against RFC 4231's published vectors.
 *
 * The TLS 1.2 AES-256-GCM suites and TLS 1.3's AES-256-GCM both rest on this HMAC. A handshake failing
 * with bad_record_mac says "the key schedule disagreed", not which part; these vectors say which part.
 */
#include <stdio.h>
#include <string.h>

#include "sler_hash.h"

static int failures;

static void check(const char *name, const uint8_t *got, const char *want_hex, size_t len) {
    static const char *digits = "0123456789abcdef";
    char want[160];
    size_t i;
    for (i = 0; i < len; i++) {
        unsigned v = 0;
        sscanf(want_hex + 2 * i, "%2x", &v);
        want[i] = (char)v;
    }
    int ok = memcmp(got, want, len) == 0;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok) {
        printf("   got  ");
        for (i = 0; i < len; i++) printf("%02x", (unsigned)got[i]);
        printf("\n   want %s\n", want_hex);
        failures++;
    }
    (void)digits;
}

int main(void) {
    uint8_t key[131], data[152], out[48];

    /* RFC 4231 case 1 */
    memset(key, 0x0b, 20);
    memcpy(data, "Hi There", 8);
    sler_hmac_sha384(key, 20, data, 8, out);
    check("RFC 4231 case 1", out,
          "afd03944d84895626b0825f4ab46907f15f9dadbe4101ec682aa034c7cebc59c"
          "faea9ea9076ede7f4af152e8b2fa9cb6", 48);

    /* RFC 4231 case 2: key "Jefe", data "what do ya want for nothing?" */
    memcpy(key, "Jefe", 4);
    memcpy(data, "what do ya want for nothing?", 28);
    sler_hmac_sha384(key, 4, data, 28, out);
    check("RFC 4231 case 2", out,
          "af45d2e376484031617f78d2b58a6b1b9c7ef464f5a01b47e42ec3736322445e"
          "8e2240ca5e69e2c78b3239ecfab21649", 48);

    /* RFC 4231 case 6: 131-byte key, which forces the long-key hash path */
    memset(key, 0xaa, 131);
    memset(data, 0xdd, 50);
    sler_hmac_sha384(key, 131, data, 50, out);
    check("RFC 4231 case 6 (long key)", out,
          "432244844dd718fc30a16cee160c7dd0732547df9c3a4ca4cbe62efb1f119c0d"
          "6c0848c61fdff8a3205de74524922ccd", 48);

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
