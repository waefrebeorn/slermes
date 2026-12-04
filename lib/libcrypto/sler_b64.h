#ifndef SLER_B64_H
#define SLER_B64_H

/* RFC 4648 base64 and PEM block extraction. The decoder is strict: no skipping of junk, no data
 * after padding, no impossible lengths. */

#include <stddef.h>
#include <stdint.h>

size_t sler_b64_encoded_len(size_t len);
size_t sler_b64_encode(const uint8_t *in, size_t len, char *out);   /* out needs len*4/3+5 */
int sler_b64_decode(const char *in, size_t len, uint8_t *out, size_t *out_len);

/* Extracts and decodes the first block labelled `label` (e.g. "PRIVATE KEY"). Returns 0 on success
 * with a malloc'd buffer in *der, -1 otherwise. */
int sler_pem_extract(const char *pem, const char *label, uint8_t **der, size_t *der_len);

#endif
