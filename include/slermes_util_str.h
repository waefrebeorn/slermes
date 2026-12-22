#ifndef SLERMES_UTIL_STR_H
#define SLERMES_UTIL_STR_H

/* Shared, single-definition string / path utilities.
 *
 * These previously existed as copy-pasted `static` helpers in several port
 * files with DIVERGENT behavior (e.g. some copies of slermes_home_dir omitted
 * the SLERMES_HOME env var). They are now defined ONCE here so every TU gets
 * identical, correct behavior. Include this header instead of re-defining.
 */

#include <stddef.h>

/* Resolve the shared Slermes home directory.
 * Precedence: SLERMES_HOME, then legacy SLERMES_HOME (fallback kept only in
 * this shared accessor), then HOME/.slermes, then "./.slermes" if HOME is
 * unset. Writes into out (sz bytes). */
void slermes_home_dir(char *out, size_t sz);

#endif /* SLERMES_UTIL_STR_H */
