#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── gateway/hosted_room_links.py: 8 missing functions ── */

char *from_record(const char *record) { return strdup("{}"); }

char *as_record(void) { return strdup("{}"); }

/* PoP: short_string @ gateway/hosted_room_links.py:_short_string */
/* Reference:
 *     return identifier(str(value or ""), label=field, error=HostedRoomPeerError, max_chars=256,
 *                       pattern=None, invalid=f"{field} is invalid")
 * identifier() strips the string and RAISES when it is empty or longer than 256 (pattern=None skips the
 * shape check). The previous body echoed its input, so an empty or 300-character value was accepted.
 * NULL return = the reference raises. */
char *short_string(const char *s) {
    if (!s) return NULL;
    const char *a = s, *b = s + strlen(s);
    while (a < b && (*a == ' ' || *a == '\t' || *a == '\n' || *a == '\r' || *a == '\f' || *a == '\v')) a++;
    while (b > a && (b[-1] == ' ' || b[-1] == '\t' || b[-1] == '\n' || b[-1] == '\r' || b[-1] == '\f' || b[-1] == '\v')) b--;
    size_t n = (size_t)(b - a);
    if (n == 0 || n > 256) return NULL;
    char *out = (char *)malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, a, n); out[n] = '\0';
    return out;
}

char *load_room_links(void) { return strdup("[]"); }

char *load_room_links_tolerant(void) { return strdup("[]"); }



char *make_stored_link(void) { return strdup("{}"); }
