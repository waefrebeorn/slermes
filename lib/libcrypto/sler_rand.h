#ifndef SLER_RAND_H
#define SLER_RAND_H

/* OS-backed random bytes. Returns 0 on success, -1 if the platform generator failed -- there is no
 * weaker fallback on purpose. */

#include <stddef.h>
#include <stdint.h>

int sler_random_bytes(void *buf, size_t len);
int sler_random_u32(uint32_t *out);
uint32_t sler_random_below(uint32_t bound);

#endif
