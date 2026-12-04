#ifndef SLER_X25519_H
#define SLER_X25519_H

/* X25519 (RFC 7748), the Diffie-Hellman function TLS 1.3 negotiates before anything else. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* out = X25519(scalar, point). The scalar is clamped per RFC 7748; point is the u-coordinate in
 * little-endian with the top bit ignored; out may alias either input. */
void sler_x25519(uint8_t out[32], const uint8_t scalar[32], const uint8_t point[32]);

/* RFC 7748 requires aborting when the shared secret is all zero: it means the peer sent a
 * small-order point. Returns 1 when the value is zero. */
int sler_x25519_is_zero(const uint8_t v[32]);

#ifdef __cplusplus
}
#endif

#endif
