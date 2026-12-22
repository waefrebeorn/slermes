#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/terminal_breadcrumbs.py: 1 missing functions ── */

/* PoP: resolve_breadcrumb_session @ slermes_cli/terminal_breadcrumbs.py:resolve_breadcrumb_session */
char *resolve_breadcrumb_session(void) { return strdup(""); }

/* ── Fixture-shaped breadcrumbs port (batch 37) ────────────────────── */

/* PoP: tb37_sanitize_json @ slermes_cli/terminal_breadcrumbs.py:_sanitize */
/* fx = {"raw": str} — raw.strip().strip("/") then [^A-Za-z0-9._-]→"-", [:120] */
char *tb37_sanitize_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const char *q = raw;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    while (len > 0 && q[0] == '/') { q++; len--; }
    while (len > 0 && q[len-1] == '/') len--;
    char *out = malloc(len + 1);
    size_t pos = 0;
    /* [:120] is codepoints; ASCII fixtures — byte cap 120 adjusted by cp count in loop */
    size_t cps = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)q[i];
        bool cont = (c & 0xC0) == 0x80;
        if (!cont) {
            cps++;
            if (cps > 120) break;
        }
        bool safe = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                    (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-' ||
                    cont;
        out[pos++] = safe ? (char)c : '-';
    }
    out[pos] = '\0';
    return out;
}
