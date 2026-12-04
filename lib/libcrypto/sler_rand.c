/* Cryptographically secure random bytes, from the OS.
 *
 * Windows' CNG is the source: BCryptGenRandom with a NULL algorithm handle and
 * BCRYPT_USE_SYSTEM_PREFERRED_RNG asks the kernel for the system-preferred generator, which is what
 * every other crypto library on the platform ends up doing. There is deliberately no fallback to
 * rand()/srand(): a caller that ignores the failure would get predictable keys, and a "working"
 * generator that is not secure is worse than an error.
 */

#include "sler_rand.h"

#include <windows.h>
#include <bcrypt.h>

int sler_random_bytes(void *buf, size_t len) {
    if (!buf && len) return -1;
    unsigned char *p = buf;
    size_t done = 0;

    /* ULONG is 32-bit, so a large request is issued in chunks rather than truncated. */
    while (done < len) {
        size_t chunk = len - done;
        if (chunk > 0x10000000u) chunk = 0x10000000u;
        NTSTATUS st = BCryptGenRandom(NULL, (PUCHAR)(p + done), (ULONG)chunk,
                                      BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        if (st != 0) return -1;      /* STATUS_SUCCESS is 0 */
        done += chunk;
    }
    return 0;
}

int sler_random_u32(uint32_t *out) {
    return sler_random_bytes(out, sizeof *out);
}

uint32_t sler_random_below(uint32_t bound) {
    /* Rejection sampling: modulo alone biases low values whenever bound does not divide 2^32. The
     * rejection limit is 2^32 rounded down to a multiple of bound, so it needs 64 bits to express
     * when bound divides 2^32 exactly. */
    if (bound < 2) return 0;
    const uint64_t range = (uint64_t)1 << 32;
    uint64_t limit = range - (range % bound);
    uint32_t v;
    for (;;) {
        if (sler_random_bytes(&v, sizeof v) != 0) return 0;
        if ((uint64_t)v < limit) return v % bound;
    }
}
