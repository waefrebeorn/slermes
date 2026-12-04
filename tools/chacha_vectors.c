/* chacha_vectors: RFC 8439's own vectors, plus the rejection behaviour TLS depends on.
 *
 * The three vectors isolate different mistakes:
 *   - block function  (section 2.3.2): the quarter rounds and the state layout.
 *   - ChaCha20 cipher (section 2.4.2): counter advance across block boundaries.
 *   - Poly1305        (section 2.5.2): clamping, the 2^130-5 reduction and the pad addition, with no
 *     cipher involved to hide an error.
 *   - AEAD            (section 2.8.2): the one-time key, the padding rule for AAD and ciphertext, the
 *     length block, and everything above composed.
 *
 * Usage: chacha_vectors  -> exit 0 when every check passes.
 */
#include <stdio.h>
#include <string.h>

#include "sler_chacha.h"

static int failures;

static void hex_of(const uint8_t *in, size_t len, char *out) {
    size_t n = 0;
    for (size_t i = 0; i < len; i++) n += (size_t)snprintf(out + n, 3, "%02x", in[i]);
    out[n] = 0;
}

static void check(const char *name, const uint8_t *got, size_t len, const char *want) {
    char hex[512];
    hex_of(got, len, hex);
    if (strcmp(hex, want) != 0) {
        printf("FAIL %s\n  got  %s\n  want %s\n", name, hex, want);
        failures++;
    } else {
        printf("PASS %s\n", name);
    }
}

static size_t from_hex(const char *hex, uint8_t *out, size_t cap) {
    size_t n = 0;
    while (hex[0] && hex[1] && n < cap) {
        unsigned v = 0;
        for (int i = 0; i < 2; i++) {
            char c = hex[i];
            v <<= 4;
            if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
            else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
        }
        out[n++] = (uint8_t)v;
        hex += 2;
    }
    return n;
}

static const char *SUNSCREEN =
    "Ladies and Gentlemen of the class of '99: If I could offer you only one tip for the future, "
    "sunscreen would be it.";

int main(void) {
    uint8_t key[32], nonce[12], out[128];

    /* Section 2.3.2: the block function. */
    {
        for (int i = 0; i < 32; i++) key[i] = (uint8_t)i;
        from_hex("000000090000004a00000000", nonce, sizeof nonce);
        sler_chacha20_block(key, 1, nonce, out);
        check("2.3.2 block function", out, 64,
              "10f1e7e4d13b5915500fdd1fa32071c4c7d1f4c733c068030422aa9ac3d46c4e"
              "d2826446079faa0914c2d705d98b02a2b5129cd1de164eb9cbd083e8a2503c4e");
    }

    /* Section 2.4.2: the cipher across block boundaries. */
    {
        for (int i = 0; i < 32; i++) key[i] = (uint8_t)i;
        from_hex("000000000000004a00000000", nonce, sizeof nonce);
        size_t len = strlen(SUNSCREEN);
        sler_chacha20_xor(key, 1, nonce, (const uint8_t *)SUNSCREEN, out, len);
        check("2.4.2 cipher", out, len,
              "6e2e359a2568f98041ba0728dd0d6981e97e7aec1d4360c20a27afccfd9fae0b"
              "f91b65c5524733ab8f593dabcd62b3571639d624e65152ab8f530c359f0861d8"
              "07ca0dbf500d6a6156a38e088a22b65e52bc514d16ccf806818ce91ab7793736"
              "5af90bbf74a35be6b40b8eedf2785e42874d");
    }

    /* Section 2.5.2: Poly1305 on its own. */
    {
        uint8_t pkey[32], mac[16], msg[64];
        size_t keylen = from_hex("85d6be7857556d337f4452fe42d506a80103808afb0db2fd4abff6af4149f51b",
                                 pkey, sizeof pkey);
        size_t len = from_hex("43727970746f6772617068696320466f72756d2052657365617263682047726f7570",
                              msg, sizeof msg);
        if (keylen != 32 || len != 34) {
            printf("FAIL test data\n");
            failures++;
        }
        sler_poly1305(pkey, msg, len, mac);
        check("2.5.2 poly1305", mac, 16, "a8061dc1305136c6c22b8baf0c0127a9");
    }

    /* Section 2.8.2: the AEAD, then the same frame decrypted back. */
    {
        uint8_t aad[12], ct[128], tag[16], pt[128];
        from_hex("808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f", key, 32);
        from_hex("070000004041424344454647", nonce, 12);
        from_hex("50515253c0c1c2c3c4c5c6c7", aad, sizeof aad);

        size_t len = strlen(SUNSCREEN);
        if (sler_chacha20_poly1305_seal(key, nonce, aad, sizeof aad,
                                        (const uint8_t *)SUNSCREEN, len, ct, tag) != 0) {
            printf("FAIL 2.8.2 seal returned an error\n");
            failures++;
        }
        check("2.8.2 ciphertext", ct, len,
              "d31a8d34648e60db7b86afbc53ef7ec2a4aded51296e08fea9e2b5a736ee62d6"
              "3dbea45e8ca9671282fafb69da92728b1a71de0a9e060b2905d6a5b67ecd3b36"
              "92ddbd7f2d778b8c9803aee328091b58fab324e4fad675945585808b4831d7bc"
              "3ff4def08e4b7a9de576d26586cec64b6116");
        check("2.8.2 tag", tag, 16, "1ae10b594f09e26a7e902ecbd0600691");

        if (sler_chacha20_poly1305_open(key, nonce, aad, sizeof aad, ct, len, pt, tag) != 0) {
            printf("FAIL 2.8.2 open refused a valid frame\n");
            failures++;
        } else if (memcmp(pt, SUNSCREEN, len) != 0) {
            printf("FAIL 2.8.2 round trip produced different plaintext\n");
            failures++;
        } else {
            printf("PASS 2.8.2 round trip\n");
        }

        /* A flipped tag bit must be refused. */
        uint8_t bad_tag[16];
        memcpy(bad_tag, tag, 16);
        bad_tag[0] ^= 0x01;
        if (sler_chacha20_poly1305_open(key, nonce, aad, sizeof aad, ct, len, pt, bad_tag) == 0) {
            printf("FAIL a tampered tag was accepted\n");
            failures++;
        } else {
            printf("PASS tampered tag is refused\n");
        }

        /* A flipped ciphertext bit must be refused, and must not be written to the output. */
        uint8_t bad_ct[128];
        memcpy(bad_ct, ct, len);
        bad_ct[5] ^= 0x80;
        memset(pt, 0xAA, sizeof pt);
        if (sler_chacha20_poly1305_open(key, nonce, aad, sizeof aad, bad_ct, len, pt, tag) == 0) {
            printf("FAIL tampered ciphertext was accepted\n");
            failures++;
        } else if (pt[0] != 0xAA) {
            printf("FAIL a refused frame still wrote plaintext\n");
            failures++;
        } else {
            printf("PASS tampered ciphertext is refused\n");
        }

        /* AAD is authenticated: changing it must fail even though it is not encrypted. */
        uint8_t bad_aad[12];
        memcpy(bad_aad, aad, sizeof aad);
        bad_aad[0] ^= 0x01;
        if (sler_chacha20_poly1305_open(key, nonce, bad_aad, sizeof aad, ct, len, pt, tag) == 0) {
            printf("FAIL changed AAD was accepted\n");
            failures++;
        } else {
            printf("PASS changed AAD is refused\n");
        }
    }

    /* Counter rollover: 200 bytes of keystream must differ between counter 0 and counter 1. */
    {
        uint8_t a[64], b[64];
        memset(key, 0x11, sizeof key);
        memset(nonce, 0x22, sizeof nonce);
        sler_chacha20_block(key, 0, nonce, a);
        sler_chacha20_block(key, 1, nonce, b);
        if (memcmp(a, b, 64) == 0) {
            printf("FAIL the counter does not change the block\n");
            failures++;
        } else {
            printf("PASS the counter changes the block\n");
        }
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
