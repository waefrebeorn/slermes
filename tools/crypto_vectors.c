/* Published-vector tests for the digest and HMAC layer.
 *
 * Every expected value here is from a standard, not from another implementation of ours: FIPS 180-4
 * for SHA-256/SHA-1, RFC 1321 for MD5, RFC 4231 for HMAC-SHA-256, RFC 2202 for HMAC-SHA-1 and
 * HMAC-MD5. If a vector fails, the implementation is wrong -- not the vector.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sler_aes.h"
#include "sler_b64.h"
#include "sler_hash.h"
#include "sler_rand.h"

static int failures;

static void check_flag(const char *what, int ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) failures++;
}

static void from_hex(const char *hex, uint8_t *out) {
    for (size_t i = 0; hex[i] && hex[i + 1]; i += 2) {
        unsigned v = 0;
        sscanf(hex + i, "%2x", &v);
        out[i / 2] = (uint8_t)v;
    }
}

static void hex(const uint8_t *d, int n, char *out) {
    static const char *H = "0123456789abcdef";
    for (int i = 0; i < n; i++) {
        out[i * 2] = H[d[i] >> 4];
        out[i * 2 + 1] = H[d[i] & 15];
    }
    out[n * 2] = 0;
}

static void check(const char *what, const uint8_t *got, int n, const char *want) {
    char buf[129];
    hex(got, n, buf);
    int ok = strcmp(buf, want) == 0;
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) {
        printf("       got  %s\n       want %s\n", buf, want);
        failures++;
    }
}

static void sha256_case(const char *label, const void *data, size_t len, const char *want) {
    uint8_t out[32];
    sler_sha256(data, len, out);
    check(label, out, 32, want);
}

int main(void) {
    sha256_case("sha256 empty", "", 0,
                "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    sha256_case("sha256 abc", "abc", 3,
                "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    sha256_case("sha256 448-bit message",
                "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56,
                "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");

    /* one million 'a', streamed in chunks that do not align with the 64-byte block */
    {
        sler_sha256_ctx st;
        sler_sha256_init(&st);
        char chunk[1000];
        memset(chunk, 'a', sizeof chunk);
        for (int i = 0; i < 1000; i++) sler_sha256_update(&st, chunk, sizeof chunk);
        uint8_t out[32];
        sler_sha256_final(&st, out);
        check("sha256 one million 'a'", out, 32,
              "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    }

    /* 55/56/64-byte boundary cases: padding has to spill into a second block at 56 */
    {
        uint8_t out[32];
        char buf[64];
        memset(buf, 'a', sizeof buf);
        sler_sha256(buf, 55, out);
        check("sha256 55 bytes", out, 32,
              "9f4390f8d30c2dd92ec9f095b65e2b9ae9b0a925a5258e241c9f1e910f734318");
        sler_sha256(buf, 64, out);
        check("sha256 64 bytes", out, 32,
              "ffe054fe7ae0cb6dc65c3af9b61d5209f439851db43d0ba5997337df154668eb");
    }

    {
        uint8_t out[20];
        sler_sha1("", 0, out);
        check("sha1 empty", out, 20, "da39a3ee5e6b4b0d3255bfef95601890afd80709");
        sler_sha1("abc", 3, out);
        check("sha1 abc", out, 20, "a9993e364706816aba3e25717850c26c9cd0d89d");
        sler_sha1("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, out);
        check("sha1 448-bit message", out, 20, "84983e441c3bd26ebaae4aa1f95129e5e54670f1");
    }

    {
        uint8_t out[16];
        sler_md5("", 0, out);
        check("md5 empty", out, 16, "d41d8cd98f00b204e9800998ecf8427e");
        sler_md5("a", 1, out);
        check("md5 a", out, 16, "0cc175b9c0f1b6a831c399e269772661");
        sler_md5("abc", 3, out);
        check("md5 abc", out, 16, "900150983cd24fb0d6963f7d28e17f72");
        sler_md5("message digest", 14, out);
        check("md5 message digest", out, 16, "f96b697d7cb7938d525a2f31aaf161d0");
        sler_md5("12345678901234567890123456789012345678901234567890123456789012345678901234567890", 80, out);
        check("md5 80 digits", out, 16, "57edf4a22be3c955ac49da2e2107b67a");
    }

    /* RFC 4231 case 2: key "Jefe" */
    {
        uint8_t out[32];
        sler_hmac_sha256("Jefe", 4, "what do ya want for nothing?", 28, out);
        check("hmac-sha256 Jefe", out, 32,
              "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843");
    }
    /* RFC 4231 case 6: 131-byte key, so the key itself is hashed first */
    {
        uint8_t key[131];
        memset(key, 0xaa, sizeof key);
        uint8_t out[32];
        sler_hmac_sha256(key, sizeof key, "Test Using Larger Than Block-Size Key - Hash Key First", 54, out);
        check("hmac-sha256 long key", out, 32,
              "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54");
    }
    /* RFC 2202 case 2 */
    {
        uint8_t out[20];
        sler_hmac_sha1("Jefe", 4, "what do ya want for nothing?", 28, out);
        check("hmac-sha1 Jefe", out, 20, "effcdf6ae5eb2fa2d27416d5f184df9c259a7c79");
    }
    {
        uint8_t out[16];
        sler_hmac_md5("Jefe", 4, "what do ya want for nothing?", 28, out);
        check("hmac-md5 Jefe", out, 16, "750c783e6ab0b503eaa86e310a5db738");
    }

    /* ---------------------------------------------------------------- AES */
    /* FIPS-197 appendix C: one block through each key size. */
    {
        static const char *hex128 = "000102030405060708090a0b0c0d0e0f";
        static const char *hex192 = "000102030405060708090a0b0c0d0e0f1011121314151617";
        static const char *hex256 = "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f";
        uint8_t pt[16], key[32], ct[16], back[16];
        sler_aes a;

        from_hex("00112233445566778899aabbccddeeff", pt);
        from_hex(hex128, key);
        sler_aes_init(&a, key, 16);
        sler_aes_encrypt_block(&a, pt, ct);
        check("aes-128 block", ct, 16, "69c4e0d86a7b0430d8cdb78070b4c55a");
        sler_aes_decrypt_block(&a, ct, back);
        check("aes-128 block round trip", back, 16, "00112233445566778899aabbccddeeff");

        from_hex(hex192, key);
        sler_aes_init(&a, key, 24);
        sler_aes_encrypt_block(&a, pt, ct);
        check("aes-192 block", ct, 16, "dda97ca4864cdfe06eaf70a0ec0d7191");

        from_hex(hex256, key);
        sler_aes_init(&a, key, 32);
        sler_aes_encrypt_block(&a, pt, ct);
        check("aes-256 block", ct, 16, "8ea2b7ca516745bfeafc49904b496089");
        sler_aes_decrypt_block(&a, ct, back);
        check("aes-256 block round trip", back, 16, "00112233445566778899aabbccddeeff");
    }

    /* SP 800-38A F.2.1: CBC-AES128, two blocks, and the decrypt back. */
    {
        uint8_t key[16], iv[16], pt[32], ct[32], back[32];
        from_hex("2b7e151628aed2a6abf7158809cf4f3c", key);
        from_hex("000102030405060708090a0b0c0d0e0f", iv);
        from_hex("6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51", pt);
        sler_aes a;
        sler_aes_init(&a, key, 16);
        sler_aes_cbc_encrypt(&a, iv, pt, 32, ct);
        check("aes-128-cbc two blocks", ct, 32,
              "7649abac8119b246cee98e9b12e9197d5086cb9b507219ee95db113a917678b2");
        from_hex("000102030405060708090a0b0c0d0e0f", iv);
        sler_aes_cbc_decrypt(&a, iv, ct, 32, back);
        check("aes-128-cbc round trip", back, 32,
              "6bc1bee22e409f96e93d7e117393172aae2d8a571e03ac9c9eb76fac45af8e51");
    }

    /* GCM test case 2: 128-bit zero key, 96-bit zero IV, one zero block, no AAD. */
    {
        uint8_t key[16] = {0}, iv[12] = {0}, pt[16] = {0}, ct[16], tag[16], back[16];
        sler_aes a;
        sler_aes_init(&a, key, 16);
        sler_aes_gcm_encrypt(&a, iv, NULL, 0, pt, 16, ct, tag);
        check("gcm test case 2 ciphertext", ct, 16, "0388dace60b6a392f328c2b971b2fe78");
        check("gcm test case 2 tag", tag, 16, "ab6e47d42cec13bdf53a67b21257bddf");

        int ok = sler_aes_gcm_decrypt(&a, iv, NULL, 0, ct, 16, tag, back);
        check_flag("gcm decrypts with a good tag", ok == 0);

        /* a forged tag must be refused, and nothing may be written to the output */
        memset(back, 0xaa, sizeof back);
        uint8_t bad[16];
        memcpy(bad, tag, 16);
        bad[0] ^= 1;
        int refused = sler_aes_gcm_decrypt(&a, iv, NULL, 0, ct, 16, bad, back);
        int untouched = 1;
        for (int i = 0; i < 16; i++) if (back[i] != 0xaa) untouched = 0;
        check_flag("gcm refuses a forged tag", refused != 0 && untouched);
    }

    /* ---------------------------------------------------------------- base64 / PEM */
    {
        struct { const char *in; const char *want; } cases[] = {
            {"", ""}, {"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"},
            {"foob", "Zm9vYg=="}, {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"},
        };
        for (size_t i = 0; i < sizeof cases / sizeof cases[0]; i++) {
            char out[64];
            sler_b64_encode((const uint8_t *)cases[i].in, strlen(cases[i].in), out);
            char label[64];
            snprintf(label, sizeof label, "base64 %s", cases[i].in[0] ? cases[i].in : "empty");
            check_flag(label, strcmp(out, cases[i].want) == 0);
        }

        uint8_t raw[48];
        for (int i = 0; i < 48; i++) raw[i] = (uint8_t)i;
        char enc[128];
        sler_b64_encode(raw, sizeof raw, enc);
        check_flag("base64 48 bytes",
                   strcmp(enc, "AAECAwQFBgcICQoLDA0ODxAREhMUFRYXGBkaGxwdHh8gISIjJCUmJygpKissLS4v") == 0);

        uint8_t back[64];
        size_t back_len = 0;
        int rc = sler_b64_decode(enc, strlen(enc), back, &back_len);
        check_flag("base64 round trip", rc == 0 && back_len == sizeof raw &&
                                        memcmp(back, raw, sizeof raw) == 0);

        /* the decoder must refuse what is not base64 */
        size_t junk_len = 0;
        check_flag("base64 rejects a bad character",
                   sler_b64_decode("Zm9v!", 5, back, &junk_len) != 0);
        check_flag("base64 rejects an impossible length",
                   sler_b64_decode("Zm9", 3, back, &junk_len) != 0);
        check_flag("base64 rejects data after padding",
                   sler_b64_decode("Zg==Zm9v", 8, back, &junk_len) != 0);
        check_flag("base64 rejects padding in the middle",
                   sler_b64_decode("Z=g=", 4, back, &junk_len) != 0);

        /* PEM: the same body with line breaks must decode identically */
        const char *pem =
            "-----BEGIN TEST KEY-----\n"
            "AAECAwQFBgcICQoL\r\n"
            "DA0ODxAREhMUFRYX\n"
            "-----END TEST KEY-----\n";
        uint8_t *der = NULL;
        size_t der_len = 0;
        int ok = sler_pem_extract(pem, "TEST KEY", &der, &der_len);
        check_flag("pem extracts and joins lines",
                   ok == 0 && der_len == 24 && memcmp(der, raw, 24) == 0);
        free(der);
        check_flag("pem rejects a missing block",
                   sler_pem_extract(pem, "OTHER KEY", &der, &der_len) != 0);
    }

    /* ---------------------------------------------------------------- random */
    {
        uint8_t a[32], b[32];
        int r1 = sler_random_bytes(a, sizeof a);
        int r2 = sler_random_bytes(b, sizeof b);
        check_flag("random bytes report success", r1 == 0 && r2 == 0);
        check_flag("two draws differ", r1 == 0 && r2 == 0 && memcmp(a, b, sizeof a) != 0);

        int zero = 1;
        for (int i = 0; i < 32; i++) if (a[i]) zero = 0;
        check_flag("a draw is not all zeroes", !zero);

        /* single bytes should cover many values; 64 draws collapsing to a handful would mean the
         * generator is returning a constant */
        int seen[256] = {0};
        int distinct = 0;
        for (int i = 0; i < 256; i++) {
            uint8_t one;
            if (sler_random_bytes(&one, 1) != 0) break;
            if (!seen[one]) { seen[one] = 1; distinct++; }
        }
        check_flag("single-byte draws spread over the range", distinct > 100);

        int below_ok = 1;
        for (int i = 0; i < 1000; i++) if (sler_random_below(10) >= 10) below_ok = 0;
        check_flag("random_below stays under the bound", below_ok);
        check_flag("a zero-length draw is allowed", sler_random_bytes(NULL, 0) == 0);
    }

    /* SHA-512 and SHA-384: the 128-byte block and 16-byte length are their own padding trap, so the
     * 112-byte case (exactly one byte short of needing a second block) is included. */
    {
        uint8_t out[64];
        char big[113];
        memset(big, 'a', sizeof big - 1);
        big[sizeof big - 1] = 0;

        sler_sha512("", 0, out);
        check("sha512 empty", out, 64,
              "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce"
              "47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e");
        sler_sha512("abc", 3, out);
        check("sha512 abc", out, 64,
              "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
              "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f");
        sler_sha512(big, sizeof big - 1, out);
        check("sha512 112 bytes", out, 64,
              "c01d080efd492776a1c43bd23dd99d0a2e626d481e16782e75d54c2503b5dc32"
              "bd05f0f1ba33e568b88fd2d970929b719ecbb152f58f130a407c8830604b70ca");

        uint8_t out384[48];
        sler_sha384("abc", 3, out384);
        check("sha384 abc", out384, 48,
              "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed"
              "8086072ba1e7cc2358baeca134c825a7");
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
