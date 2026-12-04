#ifndef SLER_ECC_H
#define SLER_ECC_H

/* ECDSA verification over NIST P-256 and P-384, in C11.
 *
 * Scope is deliberately narrow: this verifies signatures on certificates, nothing else. There is no
 * key generation, no signing, no point compression and no other curve — each of those is a place
 * where a subtle error turns into a silent accept, and none of them is needed here.
 *
 * The curve parameters are the published NIST values, held as the exact hex strings they are written
 * as elsewhere and parsed at first use, so no limb order was transcribed by hand:
 *   P-256  1.2.840.10045.3.1.7   (prime256v1 / secp256r1)
 *   P-384  1.3.132.0.34          (secp384r1)
 *   P-521  1.3.132.0.35          (secp521r1)
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SLER_EC_UNKNOWN = 0,
    SLER_EC_P256,
    SLER_EC_P384,
    SLER_EC_P521,
} sler_ec_curve;

/* Which curve a named-curve OID means. Returns SLER_EC_UNKNOWN for anything else. */
sler_ec_curve sler_ec_curve_from_oid(const char *oid);

/* Coordinate byte length for a curve (32 or 48), 0 if unknown. */
int sler_ec_coord_len(sler_ec_curve curve);

/* Verify an ECDSA signature.
 *
 *   qx, qy     big-endian affine public key coordinates, sler_ec_coord_len() bytes each
 *   hash       digest of the signed message
 *   sig        DER SEQUENCE { INTEGER r, INTEGER s }
 *
 * Returns 1 when the signature is valid, 0 when it is not, -1 on a malformed key or signature.
 */
int sler_ecdsa_verify(sler_ec_curve curve,
                      const uint8_t *qx, size_t qx_len,
                      const uint8_t *qy, size_t qy_len,
                      const uint8_t *hash, size_t hash_len,
                      const uint8_t *sig, size_t sig_len);

/* Verification with the public key given as an uncompressed point, 0x04 || X || Y. */
int sler_ecdsa_verify_point(sler_ec_curve curve, const uint8_t *point, size_t point_len,
                            const uint8_t *hash, size_t hash_len,
                            const uint8_t *sig, size_t sig_len);

#ifdef __cplusplus
}
#endif

#endif
