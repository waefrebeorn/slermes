/* ecc_probe: ECDSA verification with positive and negative controls.
 *
 * The corpus test (x509_probe) answers "does every root verify". This answers the sharper question:
 * does the verifier also REJECT? An ECDSA implementation that returns 1 unconditionally would pass a
 * corpus of valid certificates perfectly, so each certificate is verified three times here:
 *
 *   1. as issued                       -> must verify
 *   2. with one bit flipped in the hash -> must be rejected
 *   3. with the public key's x perturbed -> must be rejected (or refused as off-curve)
 *
 * Usage: ecc_probe <bundle.pem>
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sler_b64.h"
#include "sler_ecc.h"
#include "sler_hash.h"
#include "sler_x509.h"

static int checked, accepted, rejected_hash, rejected_key, refused, failures;

static void run_case(const sler_cert *cert) {
    if (!cert->is_ec) return;
    sler_ec_curve curve = sler_ec_curve_from_oid(cert->ec_curve_oid);
    if (curve == SLER_EC_UNKNOWN) return;

    uint8_t hash[64];
    size_t hash_len;
    if (cert->sig_alg && strcmp(cert->sig_alg, "ecdsa-with-SHA256") == 0) {
        sler_sha256(cert->tbs, cert->tbs_len, hash);
        hash_len = 32;
    } else if (cert->sig_alg && strcmp(cert->sig_alg, "ecdsa-with-SHA384") == 0) {
        sler_sha384(cert->tbs, cert->tbs_len, hash);
        hash_len = 48;
    } else if (cert->sig_alg && strcmp(cert->sig_alg, "ecdsa-with-SHA512") == 0) {
        sler_sha512(cert->tbs, cert->tbs_len, hash);
        hash_len = 64;
    } else if (cert->sig_alg && strcmp(cert->sig_alg, "ecdsa-with-SHA1") == 0) {
        sler_sha1(cert->tbs, cert->tbs_len, hash);
        hash_len = 20;
    } else {
        return;
    }

    checked++;

    int good = sler_ecdsa_verify_point(curve, cert->ec_point, cert->ec_point_len,
                                       hash, hash_len, cert->sig, cert->sig_len);
    if (good == 1) accepted++;
    else if (good == 0) {
        printf("FAIL %s %s: valid signature rejected\n", curve == SLER_EC_P256 ? "P-256" :
               curve == SLER_EC_P384 ? "P-384" : "P-521", cert->sig_alg);
        failures++;
    } else {
        printf("FAIL %s %s: verifier refused to run (point_len=%zu sig_len=%zu coord=%d)\n",
               curve == SLER_EC_P256 ? "P-256" : curve == SLER_EC_P384 ? "P-384" : "P-521",
               cert->sig_alg, cert->ec_point_len, cert->sig_len, sler_ec_coord_len(curve));
        failures++;
    }

    /* a single flipped bit in the digest must not verify */
    uint8_t bad_hash[64];
    memcpy(bad_hash, hash, hash_len);
    bad_hash[hash_len / 2] ^= 0x01;
    int tampered = sler_ecdsa_verify_point(curve, cert->ec_point, cert->ec_point_len,
                                           bad_hash, hash_len, cert->sig, cert->sig_len);
    if (tampered == 0) rejected_hash++;
    else if (tampered == 1) {
        printf("FAIL %s: tampered digest was accepted\n", cert->sig_alg);
        failures++;
    }

    /* perturbing the key's x coordinate must fail the on-curve or the equation check */
    size_t coord = (size_t)sler_ec_coord_len(curve);
    uint8_t *point = malloc(cert->ec_point_len);
    memcpy(point, cert->ec_point, cert->ec_point_len);
    point[1 + coord - 1] ^= 0x01;
    int bad_key = sler_ecdsa_verify_point(curve, point, cert->ec_point_len,
                                          hash, hash_len, cert->sig, cert->sig_len);
    if (bad_key == 0) rejected_key++;
    else if (bad_key < 0) refused++;
    else {
        printf("FAIL %s: off-curve public key was accepted\n", cert->sig_alg);
        failures++;
    }
    free(point);
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: ecc_probe <bundle.pem>\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 2;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *pem = malloc((size_t)size + 1);
    if (!pem) return 2;
    size_t got = fread(pem, 1, (size_t)size, f);
    pem[got] = 0;
    fclose(f);

    const char *cursor = pem;
    for (;;) {
        const char *begin = strstr(cursor, "-----BEGIN CERTIFICATE-----");
        if (!begin) break;
        const char *end = strstr(begin, "-----END CERTIFICATE-----");
        if (!end) break;
        size_t block_len = (size_t)(end - begin) + strlen("-----END CERTIFICATE-----");
        char *block = malloc(block_len + 1);
        memcpy(block, begin, block_len);
        block[block_len] = 0;

        uint8_t *der = NULL;
        size_t der_len = 0;
        if (sler_pem_extract(block, "CERTIFICATE", &der, &der_len) == 0) {
            sler_cert cert;
            if (sler_cert_parse(der, der_len, &cert) == 0) run_case(&cert);
            free(der);
        }
        free(block);
        cursor = end + strlen("-----END CERTIFICATE-----");
    }

    printf("ecdsa: checked=%d accepted=%d rejected_hash=%d rejected_key=%d refused_offcurve=%d failures=%d\n",
           checked, accepted, rejected_hash, rejected_key, refused, failures);
    free(pem);
    return failures || accepted != checked ? 1 : 0;
}
