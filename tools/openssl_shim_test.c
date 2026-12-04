/* Exercise the OpenSSL-compatible shim exactly the way the tree calls it.
 *
 * The point is the conventions, not the arithmetic: `!= 1` means failure, Update with a NULL output
 * pointer adds GCM associated data, the tag is fetched or set through ctrl between Update and Final,
 * and CBC padding is PKCS#7. Expected ciphertexts come from the published vectors already used for
 * sler_aes, so this checks the wiring rather than re-checking AES.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/md5.h>
#include <openssl/sha.h>

static int failures;

static void check(const char *what, int ok) {
    printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) failures++;
}

static void from_hex(const char *hex, unsigned char *out, size_t n) {
    for (size_t i = 0; i < n; i++) {
        unsigned v = 0;
        sscanf(hex + i * 2, "%2x", &v);
        out[i] = (unsigned char)v;
    }
}

static int hexeq(const unsigned char *d, size_t n, const char *want) {
    unsigned char expect[64];
    from_hex(want, expect, n);
    return memcmp(d, expect, n) == 0;
}

int main(void) {
    /* one-shot digests, as SHA256()/SHA1() are called in the tree */
    {
        unsigned char d[32];
        SHA256((const unsigned char *)"abc", 3, d);
        check("SHA256 one-shot", hexeq(d, 32,
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
        SHA1((const unsigned char *)"abc", 3, d);
        check("SHA1 one-shot", hexeq(d, 20, "a9993e364706816aba3e25717850c26c9cd0d89d"));
        MD5((const unsigned char *)"abc", 3, d);
        check("MD5 one-shot", hexeq(d, 16, "900150983cd24fb0d6963f7d28e17f72"));
    }

    /* streaming, split at an awkward boundary so the buffered-bytes logic is exercised */
    {
        SHA256_CTX c;
        unsigned char d[32];
        SHA256_Init(&c);
        SHA256_Update(&c, "abcdbcdecdefdefgefghfghighijhijk", 32);
        SHA256_Update(&c, "ijkljklmklmnlmnomnopnopq", 24);
        SHA256_Final(d, &c);
        check("SHA256 streaming across a split",
              hexeq(d, 32, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"));
    }

    /* HMAC, dispatched on EVP_MD */
    {
        unsigned char d[32];
        unsigned int n = 0;
        unsigned char *p = HMAC(EVP_sha256(), "Jefe", 4,
                                (const unsigned char *)"what do ya want for nothing?", 28, d, &n);
        check("HMAC-SHA256 via EVP_MD",
              p == d && n == 32 &&
              hexeq(d, 32, "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"));
    }

    /* EVP digest context */
    {
        EVP_MD_CTX *ctx = EVP_MD_CTX_new();
        unsigned char d[32];
        unsigned int n = 0;
        int ok = ctx && EVP_DigestInit_ex(ctx, EVP_sha256(), NULL) == 1 &&
                 EVP_DigestUpdate(ctx, "abc", 3) == 1 &&
                 EVP_DigestFinal_ex(ctx, d, &n) == 1 && n == 32 &&
                 hexeq(d, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
        EVP_MD_CTX_free(ctx);
        check("EVP digest context", ok);
    }

    /* AES-256-CBC round trip with the default PKCS#7 padding, the shape crypto_aes_encrypt uses */
    {
        unsigned char key[32], iv[16];
        for (int i = 0; i < 32; i++) key[i] = (unsigned char)i;
        for (int i = 0; i < 16; i++) iv[i] = (unsigned char)(0xa0 + i);
        const char *msg = "the quick brown fox jumps over the lazy dog, and then some more text";
        int len = (int)strlen(msg);

        unsigned char ct[256], pt[256];
        int outl = 0, total = 0;

        EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
        int ok = ctx && EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) == 1 &&
                 EVP_EncryptUpdate(ctx, ct, &outl, (const unsigned char *)msg, len) == 1;
        total = outl;
        ok = ok && EVP_EncryptFinal_ex(ctx, ct + total, &outl) == 1;
        total += outl;
        EVP_CIPHER_CTX_free(ctx);
        check("CBC encrypt rounds up to a whole block", ok && total == len + (16 - len % 16));

        ctx = EVP_CIPHER_CTX_new();
        ok = ctx && EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv) == 1 &&
             EVP_DecryptUpdate(ctx, pt, &outl, ct, total) == 1;
        int pt_len = outl;
        ok = ok && EVP_DecryptFinal_ex(ctx, pt + pt_len, &outl) == 1;
        pt_len += outl;
        EVP_CIPHER_CTX_free(ctx);
        check("CBC decrypt restores the plaintext",
              ok && pt_len == len && memcmp(pt, msg, (size_t)len) == 0);
    }

    /* AES-256-GCM, the exact call shape of crypto_aes_encrypt/crypto_aes_decrypt */
    {
        unsigned char key[16] = {0}, iv[12] = {0};   /* 128-bit key: the published tag is for AES-128-GCM */
        unsigned char pt_buf[16] = {0}, ct[16], got_tag[16], back[16];
        int outl = 0;

        EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
        int ok = ctx && EVP_EncryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL) == 1 &&
                 EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL) == 1 &&
                 EVP_EncryptInit_ex(ctx, NULL, NULL, key, iv) == 1 &&
                 EVP_EncryptUpdate(ctx, ct, &outl, pt_buf, 16) == 1;
        int total = outl;
        ok = ok && EVP_EncryptFinal_ex(ctx, ct + total, &outl) == 1;
        total += outl;
        ok = ok && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16, got_tag) == 1;
        EVP_CIPHER_CTX_free(ctx);
        check("GCM tag is the test-case-2 tag", ok && hexeq(got_tag, 16,
              "ab6e47d42cec13bdf53a67b21257bddf"));

        ctx = EVP_CIPHER_CTX_new();
        ok = ctx && EVP_DecryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL) == 1 &&
             EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL) == 1 &&
             EVP_DecryptInit_ex(ctx, NULL, NULL, key, iv) == 1 &&
             EVP_DecryptUpdate(ctx, back, &outl, ct, 16) == 1;
        int back_len = outl;
        ok = ok && EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, got_tag) == 1;
        ok = ok && EVP_DecryptFinal_ex(ctx, back + back_len, &outl) == 1;
        back_len += outl;
        EVP_CIPHER_CTX_free(ctx);
        check("GCM decrypt accepts the tag", ok && back_len == 16 && memcmp(back, pt_buf, 16) == 0);

        /* a forged tag must fail the Final call, which is how the call sites detect tampering */
        got_tag[0] ^= 1;
        ctx = EVP_CIPHER_CTX_new();
        ok = ctx && EVP_DecryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL) == 1 &&
             EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL) == 1 &&
             EVP_DecryptInit_ex(ctx, NULL, NULL, key, iv) == 1 &&
             EVP_DecryptUpdate(ctx, back, &outl, ct, 16) == 1 &&
             EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, 16, got_tag) == 1;
        int rejected = ok && EVP_DecryptFinal_ex(ctx, back, &outl) == 0;
        EVP_CIPHER_CTX_free(ctx);
        check("GCM refuses a forged tag at Final", rejected);
    }

    /* GCM with associated data, added the way OpenSSL documents it: Update with a NULL output */
    {
        unsigned char key[16] = {0}, iv[12] = {0};
        unsigned char pt_buf[8] = {0};
        unsigned char ct[16], tag1[16], tag2[16];
        int outl = 0;

        EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
        EVP_EncryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL);
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL);
        EVP_EncryptInit_ex(ctx, NULL, NULL, key, iv);
        EVP_EncryptUpdate(ctx, NULL, &outl, (const unsigned char *)"header", 6);
        EVP_EncryptUpdate(ctx, ct, &outl, pt_buf, 8);
        EVP_EncryptFinal_ex(ctx, ct + 8, &outl);
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16, tag1);
        EVP_CIPHER_CTX_free(ctx);

        ctx = EVP_CIPHER_CTX_new();
        EVP_EncryptInit_ex(ctx, EVP_aes_128_gcm(), NULL, NULL, NULL);
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, 12, NULL);
        EVP_EncryptInit_ex(ctx, NULL, NULL, key, iv);
        EVP_EncryptUpdate(ctx, ct, &outl, pt_buf, 8);
        EVP_EncryptFinal_ex(ctx, ct + 8, &outl);
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, 16, tag2);
        EVP_CIPHER_CTX_free(ctx);

        check("AAD changes the tag", memcmp(tag1, tag2, 16) != 0);
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
