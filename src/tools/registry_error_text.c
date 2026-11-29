#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "registry_error_text.h"

/* PoP: registry_bound_error_text @ tools/registry.py:_bound_error_text */
/* Returns malloc'd bounded error text. Caller frees.
 *
 * Two defects fixed here, both from constants that were invented rather than read:
 *   - the cap was 4000 with a comment naming _MAX_TOOL_ERROR_CHARS, which is 2048;
 *   - the marker was the ASCII "...[TRUNCATED]" where Python appends "… [truncated]" (15 bytes UTF-8).
 * A caller comparing bounded error text byte-for-byte could never match, and 4000 chars let nearly twice the
 * intended body into model context.
 *
 * Also character-based, not byte-based: Python's len() counts code points, so cutting at 2048 BYTES would slice a
 * multi-byte character in half and truncate early for any non-ASCII error. The cut walks UTF-8 continuation bytes.
 */
#define REG_MAX_TOOL_ERROR_CHARS 2048
static const char REG_TRUNCATION_MARKER[] = "\xe2\x80\xa6\x20\x5b\x74\x72\x75\x6e\x63\x61\x74\x65\x64\x5d";

char *registry_bound_error_text(const char *text) {
    if (!text) return strdup("");
    /* count code points to the cap */
    size_t chars = 0;
    const char *cut = text;
    while (*cut && chars < REG_MAX_TOOL_ERROR_CHARS) {
        unsigned char c = (unsigned char)*cut;
        cut += (c < 0x80) ? 1 : ((c >> 5) == 0x6) ? 2 : ((c >> 4) == 0xE) ? 3 : ((c >> 3) == 0x1E) ? 4 : 1;
        chars++;
    }
    if (!*cut) return strdup(text);                 /* fits: whole text, unchanged */
    size_t head = (size_t)(cut - text);
    size_t mlen = strlen(REG_TRUNCATION_MARKER);
    char *out = (char *)malloc(head + mlen + 1);
    if (!out) return NULL;
    memcpy(out, text, head);
    memcpy(out + head, REG_TRUNCATION_MARKER, mlen);
    out[head + mlen] = '\0';
    return out;
}
