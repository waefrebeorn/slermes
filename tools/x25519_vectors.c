/* x25519_vectors: RFC 7748's function vectors and its Diffie-Hellman exchange.
 *
 * The two function vectors use arbitrary u-coordinates, not the base point, so they exercise the
 * ladder rather than a special case. The exchange vector is the one that matters in practice: two
 * private keys that must produce each other's public keys and one shared secret, which fails if the
 * clamping or the final inversion is wrong in a way the function vectors happen to miss.
 *
 * Usage: x25519_vectors  -> exit 0 when every check passes.
 */
#include <stdio.h>
#include <string.h>

#include "sler_x25519.h"

static int failures;

static size_t from_hex(const char *hex, uint8_t *out, size_t cap) {
    size_t n = 0;
    while (hex[0] && hex[1] && n < cap) {
        unsigned v = 0;
        for (int i = 0; i < 2; i++) {
            char c = hex[i];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
        }
        out[n++] = (uint8_t)v;
        hex += 2;
    }
    return n;
}

static void check(const char *name, const uint8_t *got, const char *want) {
    char hex[80];
    size_t n = 0;
    for (int i = 0; i < 32; i++) n += (size_t)snprintf(hex + n, 3, "%02x", got[i]);
    hex[n] = 0;
    if (strcmp(hex, want) != 0) {
        printf("FAIL %s\n  got  %s\n  want %s\n", name, hex, want);
        failures++;
    } else {
        printf("PASS %s\n", name);
    }
}

int main(void) {
    uint8_t scalar[32], point[32], out[32];

    {
        from_hex("a546e36bf0527c9d3b16154b82465edd62144c0ac1fc5a18506a2244ba449ac4", scalar, 32);
        from_hex("e6db6867583030db3594c1a424b15f7c726624ec26b3353b10a903a6d0ab1c4c", point, 32);
        sler_x25519(out, scalar, point);
        check("5.2 X25519 #1", out, "c3da55379de9c6908e94ea4df28d084f32eccf03491c71f754b4075577a28552");
    }

    {
        from_hex("4b66e9d4d1b4673c5ad22691957d6af5c11b6421e0ea01d42ca4169e7918ba0d", scalar, 32);
        from_hex("e5210f12786811d3f4b7959d0538ae2c31dbe7106fc03c3efc4cd549c715a493", point, 32);
        sler_x25519(out, scalar, point);
        check("5.2 X25519 #2", out, "95cbde9476e8907d7aade45cb4b873f88b595a68799fa152e6f8f7647aac7957");
    }

    /* 6.1: the exchange. */
    {
        uint8_t a_priv[32], b_priv[32], a_pub[32], b_pub[32];
        uint8_t base[32] = {9};
        uint8_t s1[32], s2[32];

        from_hex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a", a_priv, 32);
        from_hex("5dab087e624a8a4b79e17f8b83800ee66f3bb1292618b6fd1c2f8b27ff88e0eb", b_priv, 32);

        sler_x25519(a_pub, a_priv, base);
        check("6.1 Alice public", a_pub, "8520f0098930a754748b7ddcb43ef75a0dbf3a0d26381af4eba4a98eaa9b4e6a");

        sler_x25519(b_pub, b_priv, base);
        check("6.1 Bob public", b_pub, "de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f");

        sler_x25519(s1, a_priv, b_pub);
        sler_x25519(s2, b_priv, a_pub);
        check("6.1 shared secret (Alice side)", s1, "4a5d9d5ba4ce2de1728e3bf480350f25e07e21c947d19e3376f09b3c1e161742");
        if (memcmp(s1, s2, 32) != 0) {
            printf("FAIL 6.1 the two sides disagree\n");
            failures++;
        } else {
            printf("PASS 6.1 the two sides agree\n");
        }
        if (sler_x25519_is_zero(s1)) {
            printf("FAIL 6.1 a real secret was reported as zero\n");
            failures++;
        } else {
            printf("PASS 6.1 a real secret is not zero\n");
        }
    }

    /* A small-order point yields the all-zero secret, which the RFC says to treat as an abort. */
    {
        uint8_t a_priv[32];
        memset(a_priv, 0x42, sizeof a_priv);
        uint8_t zero_point[32];
        memset(zero_point, 0, sizeof zero_point);

        sler_x25519(out, a_priv, zero_point);
        if (!sler_x25519_is_zero(out)) {
            printf("FAIL the zero point did not produce a zero secret\n");
            failures++;
        } else {
            printf("PASS the zero point produces a zero secret\n");
        }
    }

    /* In-place operation must equal out-of-place. */
    {
        uint8_t a_priv[32], b_pub[32], copy[32];
        from_hex("77076d0a7318a57d3c16c17251b26645df4c2f87ebc0992ab177fba51db92c2a", a_priv, 32);
        from_hex("de9edb7d7b7dc1b4d35b61c2ece435373f8343c85b78674dadfc7e146f882b4f", b_pub, 32);
        memcpy(copy, b_pub, 32);
        sler_x25519(copy, a_priv, copy);
        sler_x25519(out, a_priv, b_pub);
        if (memcmp(copy, out, 32) != 0) {
            printf("FAIL in-place output differs\n");
            failures++;
        } else {
            printf("PASS in-place output matches\n");
        }
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
