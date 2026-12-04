/* hkdf_vectors: RFC 5869 cases 1-3, plus the properties TLS 1.3 depends on.
 *
 * The expected values are the RFC's own, but they were also checked against an independent HKDF
 * written from the RFC with Python's hashlib/hmac -- two implementations agreeing with the RFC is
 * the only version of this test worth having.
 *
 * Usage: hkdf_vectors  -> exit 0 when every check passes.
 */
#include <stdio.h>
#include <string.h>

#include "sler_hkdf.h"

static int failures;

static void check(const char *name, const uint8_t *got, size_t got_len, const char *want_hex) {
    char hex[1024];
    size_t n = 0;
    for (size_t i = 0; i < got_len && n + 3 < sizeof hex; i++)
        n += (size_t)snprintf(hex + n, sizeof hex - n, "%02x", got[i]);
    hex[n] = 0;

    if (strcmp(hex, want_hex) != 0) {
        printf("FAIL %s\n  got  %s\n  want %s\n", name, hex, want_hex);
        failures++;
    } else {
        printf("PASS %s\n", name);
    }
}

int main(void) {
    uint8_t okm[82];
    uint8_t prk[32];

    /* Case 1: basic. */
    {
        uint8_t ikm[22], salt[13], info[10];
        memset(ikm, 0x0b, sizeof ikm);
        for (int i = 0; i < 13; i++) salt[i] = (uint8_t)i;
        for (int i = 0; i < 10; i++) info[i] = (uint8_t)(0xf0 + i);

        sler_hkdf_extract(prk, salt, sizeof salt, ikm, sizeof ikm);
        check("case 1 PRK", prk, 32,
              "077709362c2e32df0ddc3f0dc47bba6390b6c73bb50f9c3122ec844ad7c2b3e5");
        sler_hkdf_expand(okm, 42, prk, info, sizeof info);
        check("case 1 OKM", okm, 42,
              "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf"
              "34007208d5b887185865");
    }

    /* Case 2: longer inputs and output than one hash block. */
    {
        uint8_t ikm[80], salt[80], info[80];
        for (int i = 0; i < 80; i++) {
            ikm[i] = (uint8_t)i;
            salt[i] = (uint8_t)(0x60 + i);
            info[i] = (uint8_t)(0xb0 + i);
        }

        sler_hkdf_extract(prk, salt, sizeof salt, ikm, sizeof ikm);
        check("case 2 PRK", prk, 32,
              "06a6b88c5853361a06104c9ceb35b45cef760014904671014a193f40c15fc244");
        sler_hkdf_expand(okm, 82, prk, info, sizeof info);
        check("case 2 OKM", okm, 82,
              "b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c"
              "59045a99cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71"
              "cc30c58179ec3e87c14c01d5c1f3434f1d87");
    }

    /* Case 3: empty salt and empty info -- the salt becomes HashLen zeros. */
    {
        uint8_t ikm[22];
        memset(ikm, 0x0b, sizeof ikm);

        sler_hkdf_extract(prk, NULL, 0, ikm, sizeof ikm);
        check("case 3 PRK", prk, 32,
              "19ef24a32c717b167f33a91d6f648bdf96596776afdb6377ac434c1c293ccb04");
        sler_hkdf_expand(okm, 42, prk, NULL, 0);
        check("case 3 OKM", okm, 42,
              "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d"
              "9d201395faa4b61a96c8");
    }

    /* Properties the TLS 1.3 key schedule relies on: the output is a prefix property (DKLen can grow
     * without changing the start), and one byte of salt change moves everything. */
    {
        uint8_t a[64], b[64], salt_a[16] = {1}, salt_b[16] = {2}, ikm[16] = {7};
        sler_hkdf(a, 64, salt_a, sizeof salt_a, ikm, sizeof ikm, (const uint8_t *)"tls13", 5);
        sler_hkdf(b, 32, salt_a, sizeof salt_a, ikm, sizeof ikm, (const uint8_t *)"tls13", 5);
        if (memcmp(a, b, 32) != 0) {
            printf("FAIL expand is not prefix-consistent\n");
            failures++;
        } else {
            printf("PASS expand is prefix-consistent\n");
        }

        sler_hkdf(b, 32, salt_b, sizeof salt_b, ikm, sizeof ikm, (const uint8_t *)"tls13", 5);
        if (memcmp(a, b, 32) == 0) {
            printf("FAIL a changed salt did not change the output\n");
            failures++;
        } else {
            printf("PASS a changed salt changes the output\n");
        }

        if (sler_hkdf_expand(a, 255 * 32 + 1, prk, NULL, 0) != -1) {
            printf("FAIL over-long expand was allowed\n");
            failures++;
        } else {
            printf("PASS over-long expand is refused\n");
        }
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
