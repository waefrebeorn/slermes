/* py_whitespace.h -- Python's str.strip() / str.split() whitespace set, for C ports.
 *
 * Measured, not assumed (CPython 3.14, this box):
 *
 *     ("\u00a0A\u00a0").strip()      -> "A"
 *     ("A\u00a0B").split()           -> ["A", "B"]
 *     ("\u3000A").strip()            -> "A"
 *     chr(cp).isspace() is true for 29 code points, and BOTH strip() and split() honour all of them
 *
 * The ASCII six (space \t \n \r \f \v) are what most ports implement; that is wrong for any UTF-8 text
 * that carries a non-breaking space (U+00A0 -- extremely common in copied web text and in agent output),
 * the C0 separators U+001C..U+001F, or the Unicode spaces U+1680, U+2000..U+200A, U+2028, U+2029, U+202F,
 * U+205F, U+3000.
 *
 * Usage:
 *
 *     const char *b, *e;
 *     py_strip_bounds(text, &b, &e);     // b..e is the stripped content (empty when text is all space)
 *     py_ws_skip(&p);                    // advance p past one whitespace character, if any
 *
 * The functions never allocate and never move the input; they only narrow it.
 */
#ifndef SLERMES_PY_WHITESPACE_H
#define SLERMES_PY_WHITESPACE_H

#include <string.h>

/* Length in bytes of the Python-whitespace code point starting at p, or 0 if p is not one. */
static inline int py_ws_len(const char *p) {
    unsigned char c = (unsigned char)p[0];
    /* ASCII: space, \t \n \v \f \r, and the C0 separators U+001C..U+001F */
    if (c == ' ' || (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x1F)) return 1;
    if (c == 0xC2) {                        /* U+0085, U+00A0 */
        unsigned char d = (unsigned char)p[1];
        if (d == 0x85 || d == 0xA0) return 2;
        return 0;
    }
    if (c == 0xE1) {                        /* U+1680 */
        if ((unsigned char)p[1] == 0x9A && (unsigned char)p[2] == 0x80) return 3;
        return 0;
    }
    if (c == 0xE2) {                        /* U+2000..U+200A, U+2028, U+2029, U+202F, U+205F */
        unsigned char d = (unsigned char)p[1], e = (unsigned char)p[2];
        if (d == 0x80 && ((e >= 0x80 && e <= 0x8A) || e == 0xA8 || e == 0xA9 || e == 0xAF)) return 3;
        if (d == 0x81 && e == 0x9F) return 3;
        return 0;
    }
    if (c == 0xE3) {                        /* U+3000 */
        if ((unsigned char)p[1] == 0x80 && (unsigned char)p[2] == 0x80) return 3;
        return 0;
    }
    return 0;
}

/* Advance *pp past one whitespace character. Returns 1 when it advanced. */
static inline int py_ws_skip(const char **pp) {
    int n = py_ws_len(*pp);
    if (n > 0) { *pp += n; return 1; }
    return 0;
}

/* Byte length of the Python-whitespace code point ENDING just before e, or 0. Tries 1..3 bytes back. */
static inline int py_ws_len_back(const char *b, const char *e) {
    if (e <= b) return 0;
    for (int n = 1; n <= 3; n++) {
        const char *p = e - n;
        if (p < b) break;
        /* an ASCII byte never starts a multi-byte sequence, and a continuation byte (10xxxxxx) never
         * starts one either -- so only accept a start byte that reaches exactly e */
        unsigned char c = (unsigned char)*p;
        if (c >= 0x80 && c < 0xC0) continue;
        if (py_ws_len(p) == n) return n;
    }
    return 0;
}

/* Narrow [*b, *e) to the Python-stripped content. */
static inline void py_strip_bounds(const char *text, const char **b, const char **e) {
    const char *start = text ? text : "";
    const char *end = start + strlen(start);
    while (*start) {
        int n = py_ws_len(start);
        if (!n) break;
        start += n;
    }
    while (end > start) {
        int n = py_ws_len_back(start, end);
        if (!n) break;
        end -= n;
    }
    *b = start;
    *e = end;
}

#endif /* SLERMES_PY_WHITESPACE_H */
