/* Shared string / path utilities — single canonical definitions.
 * See include/slermes_util_str.h. Replaces divergent copy-pasted helpers. */

#include "slermes_util_str.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void slermes_home_dir(char *out, size_t sz) {
    if (!out || sz == 0) return;
    /* Slermes identity first (docs/slermes-organization.md SS1): SLERMES_HOME,
     * then the legacy SLERMES_HOME as fallback in this one shared accessor,
     * then HOME/.slermes. PoP ports that mirror the reference's env handling
     * keep their own copies until their gates are re-measured. */
    const char *h = getenv("SLERMES_HOME");
    if (h && h[0]) { snprintf(out, sz, "%s", h); return; }
    h = getenv("SLERMES_HOME");
    if (h && h[0]) { snprintf(out, sz, "%s", h); return; }
    h = getenv("HOME");
    snprintf(out, sz, "%s/.slermes", h ? h : ".");
}
