/* rsa_pss_test: RFC 8448's CertificateVerify signature, verified from scratch.
 *
 * TLS 1.3 does not allow PKCS#1 v1.5 signatures in CertificateVerify: the scheme is RSA-PSS, which
 * means a client that can only do v1.5 cannot check the certificate proof at the centre of the
 * handshake. This exercises PSS verification against the trace's own signature, made by an
 * independent implementation over a transcript that this file rebuilds.
 *
 * Inputs from RFC 8448 section 3:
 *   - the server certificate's RSA modulus and exponent (1024-bit key, a deliberately small one)
 *   - its CertificateVerify signature, rsa_pss_rsae_sha256, 128 octets
 *   - the transcript hash through the Certificate message
 *
 * Before these constants were written, the signature was verified with the `cryptography` package's
 * RSA-PSS verifier over the same reconstructed message, so passing here means agreeing with a real
 * TLS implementation.
 */
#include <stdio.h>
#include <string.h>

#include "sler_hash.h"
#include "sler_rsa.h"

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

static void check(const char *name, int ok) {
    if (ok) {
        printf("PASS %s\n", name);
    } else {
        printf("FAIL %s\n", name);
        failures++;
    }
}

static const char *MODULUS =
    "b4bb498f8279303d980836399b36c6988c0c68de55e1bdb826d3901a2461eafd2de49a91d015abbc9a95137ace6c1af19eaa6af98c7ced43120998e187a80ee0ccb0524b1b018c3e0b63264d449a6d38e22a5fda430846748030530ef0461c8ca9d9efbfae8ea6d1d03e2bd193eff0ab9a8002c47428a6d35a8d88d79f7f1e3f";

static const char *EXPONENT = "010001";

static const char *SIGNATURE =
    "5a747c5d88fa9bd2e55ab085a61015b7211f824cd484145ab3ff52f1fda8477b0b7abc90db78e2d33a5c141a078653fa6bef780c5ea248eeaaa785c4f394cab6d30bbe8d4859ee511f602957b15411ac027671459e46445c9ea58c181e818e95b8c3fb0bf3278409d3be152a3da5043e063dda65cdf5aea20d53dfacd42f74f3";

static const char *TRANSCRIPT_HASH =
    "764d6632b3c35c3f3205e3499ac3edbaabb88295fba751461d3678e2e5ea0687";

/* The message a TLS 1.3 CertificateVerify signs (RFC 8446 section 4.4.3): 64 spaces, the context
 * string, a zero separator, then the transcript hash. */
static void signed_message(const uint8_t transcript[32], uint8_t *out, size_t *out_len) {
    static const char context[] = "TLS 1.3, server CertificateVerify";
    size_t n = 0;
    memset(out, 0x20, 64);
    n = 64;
    memcpy(out + n, context, sizeof context);        /* includes the NUL, which is the separator */
    n += sizeof context;
    memcpy(out + n, transcript, 32);
    n += 32;
    *out_len = n;
}

int main(void) {
    uint8_t n[192], e[8], sig[256], th[32];
    size_t n_len = from_hex(MODULUS, n, sizeof n);
    size_t e_len = from_hex(EXPONENT, e, sizeof e);
    size_t sig_len = from_hex(SIGNATURE, sig, sizeof sig);
    size_t th_len = from_hex(TRANSCRIPT_HASH, th, sizeof th);

    check("modulus is 128 octets", n_len == 128);
    check("exponent is 65537", e_len == 3 && e[0] == 0x01 && e[1] == 0x00 && e[2] == 0x01);
    check("signature is 128 octets", sig_len == 128);
    check("transcript hash is 32 octets", th_len == 32);

    uint8_t msg[256], hash[32];
    size_t msg_len = 0;
    signed_message(th, msg, &msg_len);
    sler_sha256(msg, msg_len, hash);

    check("the trace's CertificateVerify verifies",
          sler_rsa_pss_verify(n, n_len, e, e_len, hash, 32, 32, sig, sig_len) == 0);

    /* Every rejection below is a forgery the scheme is supposed to stop. */
    {
        uint8_t bad[256];
        memcpy(bad, sig, sig_len);
        bad[sig_len - 1] ^= 0x01;
        check("a flipped signature bit is refused",
              sler_rsa_pss_verify(n, n_len, e, e_len, hash, 32, 32, bad, sig_len) != 0);
    }

    {
        uint8_t other[32];
        memcpy(other, th, 32);
        other[0] ^= 0x01;
        uint8_t m2[256], h2[32];
        size_t m2_len = 0;
        signed_message(other, m2, &m2_len);
        sler_sha256(m2, m2_len, h2);
        check("a different transcript is refused",
              sler_rsa_pss_verify(n, n_len, e, e_len, h2, 32, 32, sig, sig_len) != 0);
    }

    /* The salt length is part of the scheme: 32 for SHA-256, and a caller that guesses is refused. */
    check("the wrong salt length is refused",
          sler_rsa_pss_verify(n, n_len, e, e_len, hash, 32, 20, sig, sig_len) != 0);

    /* A signature that is not the modulus size cannot be one. */
    check("a short signature is refused",
          sler_rsa_pss_verify(n, n_len, e, e_len, hash, 32, 32, sig, sig_len - 1) != 0);

    /* And the same signature must not verify under a different modulus. */
    {
        uint8_t other_n[128];
        memcpy(other_n, n, 128);
        other_n[100] ^= 0x01;
        check("a different modulus is refused",
              sler_rsa_pss_verify(other_n, 128, e, e_len, hash, 32, 32, sig, sig_len) != 0);
    }

    /* v1.5 verification must not accept a PSS signature: the two schemes are not interchangeable. */
    {
        static const uint8_t digest_info_sha256[] = {0x30, 0x31, 0x30, 0x0d, 0x06, 0x09, 0x60,
                                                     0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02,
                                                     0x01, 0x05, 0x00, 0x04, 0x20};
        check("PKCS#1 v1.5 does not accept a PSS signature",
              sler_rsa_verify_pkcs1(n, n_len, e, e_len, hash, 32, digest_info_sha256,
                                    sizeof digest_info_sha256, sig, sig_len) != 0);
    }

    printf(failures ? "FAILURES %d\n" : "ALL PASS\n", failures);
    return failures ? 1 : 0;
}
