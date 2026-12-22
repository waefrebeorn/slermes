/* session_export_bits.c -- self-contained ports that need no logger/json deps.
 * Keeping them out of session_export_wrappers.c lets a gate link just this file.
 */
#include <stdlib.h>
#include <string.h>

/* _heading_text -- slermes_cli/session_export.py:
 *   return " ".join(str(value).splitlines()).strip() or "unknown"
 * splitlines() breaks on line ends (a RUN yields empty pieces, so the join keeps one space
 * per break); only the ends are stripped; an empty result becomes "unknown". */
static int sx_is_break(unsigned char c) {
    return c == 10 || c == 13 || c == 11 || c == 12 || c == 28 || c == 29 || c == 30 || c == 133;
}
static int sx_is_space(unsigned char c) {
    return c == 32 || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}
char *_heading_text(const char *value) {
    const char *v = value ? value : "";
    size_t n = strlen(v);
    char *joined = (char *)malloc(n + 1);
    if (!joined) return NULL;
    size_t o = 0;
    for (size_t i = 0; i < n;) {
        unsigned char c = (unsigned char)v[i];
        if (sx_is_break(c)) {
            joined[o++] = 32;
            i++;
            if (c == 13 && i < n && (unsigned char)v[i] == 10) i++;
            continue;
        }
        joined[o++] = (char)c;
        i++;
    }
    joined[o] = 0;
    size_t start = 0;
    while (start < o && sx_is_space((unsigned char)joined[start])) start++;
    size_t end = o;
    while (end > start && sx_is_space((unsigned char)joined[end - 1])) end--;
    size_t len = end - start;
    char *out;
    if (len == 0) {
        out = (char *)malloc(8);
        if (out) memcpy(out, "unknown", 8);
        free(joined);
        return out;
    }
    out = (char *)malloc(len + 1);
    if (out) { memcpy(out, joined + start, len); out[len] = 0; }
    free(joined);
    return out;
}
