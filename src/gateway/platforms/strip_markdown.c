/* strip_markdown.c -- port of gateway/platforms/helpers.py:strip_markdown
 *
 * The reference is seven ordered regex substitutions, then the link rule, then a newline squeeze and
 * str.strip():
 *
 *   _STRIP_RULES = (
 *     (r"\*\*(.+?)\*\*", r"\1", DOTALL),
 *     (r"\*(.+?)\*", r"\1", DOTALL),
 *     (r"\b__(?![\s_])(.+?)(?<![\s_])__\b", r"\1", DOTALL),
 *     (r"\b_(?![\s_])(.+?)(?<![\s_])_\b", r"\1", DOTALL),
 *     (r"```[a-zA-Z0-9_+-]*\n?", ""),
 *     (r"`(.+?)`", r"\1"),
 *     (r"^#{1,6}\s+", "", MULTILINE),
 *   )
 *   _MD_LINK_RE = r"\[([^\]]+)\]\(([^\)]+)\)"
 *   _NEWLINE_SQUEEZE_RE = r"\n{3,}" -> "\n\n"
 *
 * POSIX ERE (lib/libregex) has neither lazy quantifiers nor lookarounds, so each rule is a hand
 * scan below. The important properties are kept: non-greedy pairing, at-least-one-character inner,
 * the underscore rules' word boundaries and whitespace guards, and the exact order -- bold before
 * italic, which is why "**x**" renders as "x" instead of "*x*".
 *
 * This exists because bb_format_message was a character loop that dropped EVERY "_" followed by a
 * different character, mangling identifiers: "sess_abc" became "sessabc" where the reference returns
 * the text unchanged.
 */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct { char *p; size_t n, cap; } sb_t;

static int sb_put(sb_t *b, const char *s, size_t n) {
    if (b->n + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 64;
        while (cap < b->n + n + 1) cap *= 2;
        char *q = realloc(b->p, cap);
        if (!q) return 0;
        b->p = q; b->cap = cap;
    }
    if (n) memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = '\0';
    return 1;
}
static int sb_putc(sb_t *b, char c) { return sb_put(b, &c, 1); }

static int is_word(int c) { return isalnum(c) || c == '_'; }
static int is_ws(int c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }

/* Non-greedy pairs: find `open`, then the NEAREST following `close` at least one char later. */
static char *rule_pair(const char *s, const char *open, size_t olen, const char *close, size_t clen) {
    sb_t out = {NULL, 0, 0};
    if (!sb_put(&out, "", 0)) return NULL;
    const char *p = s;
    while (*p) {
        if (strncmp(p, open, olen) == 0) {
            const char *inner = p + olen;
            const char *q = inner + 1;                 /* (.+?) needs >= 1 char */
            const char *hit = NULL;
            for (; *q; q++) {
                if (strncmp(q, close, clen) == 0) { hit = q; break; }
            }
            if (hit) {
                sb_put(&out, inner, (size_t)(hit - inner));
                p = hit + clen;
                continue;
            }
        }
        sb_putc(&out, *p++);
    }
    return out.p;
}

/* \b_ (?![\s_]) ... (?![\s_]) _\b   -- underscores only when they DELIMIT emphasis, never inside words. */
static char *rule_underscore(const char *s, size_t ulen) {
    sb_t out = {NULL, 0, 0};
    if (!sb_put(&out, "", 0)) return NULL;
    const char *p = s;
    while (*p) {
        int at_boundary = (p == s) || !is_word((unsigned char)p[-1]);
        if (at_boundary && strncmp(p, ulen == 2 ? "__" : "_", ulen) == 0) {
            const char *inner = p + ulen;
            if (*inner && !is_ws((unsigned char)*inner) && *inner != '_') {
                const char *q = inner + 1;
                const char *hit = NULL;
                for (; *q; q++) {
                    if (strncmp(q, ulen == 2 ? "__" : "_", ulen) == 0) {
                        /* closing run: char before must be non-space/non-underscore, char after must be a boundary */
                        if (!is_ws((unsigned char)q[-1]) && q[-1] != '_') {
                            char nxt = q[ulen];
                            if (nxt == '\0' || !is_word((unsigned char)nxt)) { hit = q; break; }
                        }
                    }
                }
                if (hit) {
                    sb_put(&out, inner, (size_t)(hit - inner));
                    p = hit + ulen;
                    continue;
                }
            }
        }
        sb_putc(&out, *p++);
    }
    return out.p;
}

/* ```[a-zA-Z0-9_+-]*\n?  -> "" */
static char *rule_fence(const char *s) {
    sb_t out = {NULL, 0, 0};
    if (!sb_put(&out, "", 0)) return NULL;
    const char *p = s;
    while (*p) {
        if (strncmp(p, "```", 3) == 0) {
            const char *q = p + 3;
            while (*q && (isalnum((unsigned char)*q) || *q == '_' || *q == '+' || *q == '-')) q++;
            if (*q == '\n') q++;
            p = q;
            continue;
        }
        sb_putc(&out, *p++);
    }
    return out.p;
}

/* ^#{1,6}\s+  (MULTILINE) -> "" */
static char *rule_headings(const char *s) {
    sb_t out = {NULL, 0, 0};
    if (!sb_put(&out, "", 0)) return NULL;
    int line_start = 1;
    for (const char *p = s; *p; ) {
        if (line_start) {
            int n = 0;
            while (n < 6 && p[n] == '#') n++;
            if (n > 0 && is_ws((unsigned char)p[n])) {
                const char *q = p + n;
                while (is_ws((unsigned char)*q) && *q != '\n') q++;   /* \s+ but stop at the newline */
                if (*q == '\n') q++;
                p = q;
                line_start = 1;
                continue;
            }
        }
        line_start = (*p == '\n');
        sb_putc(&out, *p++);
    }
    return out.p;
}

/* [label](target): keep the label, or for http(s) targets "label\ntarget" when requested. */
static char *rule_links(const char *s, int keep_link_targets) {
    sb_t out = {NULL, 0, 0};
    if (!sb_put(&out, "", 0)) return NULL;
    const char *p = s;
    while (*p) {
        if (*p == '[') {
            const char *close_br = strchr(p + 1, ']');
            if (close_br && close_br[1] == '(') {
                const char *close_par = strchr(close_br + 2, ')');
                if (close_par && (close_br > p + 1) && (close_par > close_br + 2)) {
                    /* group1 = text between [ ]; group2 = text between ( ) */
                    const char *l0 = p + 1, *l1 = close_br;
                    const char *t0 = close_br + 2, *t1 = close_par;
                    while (l0 < l1 && isspace((unsigned char)*l0)) l0++;
                    while (l1 > l0 && isspace((unsigned char)l1[-1])) l1--;
                    while (t0 < t1 && isspace((unsigned char)*t0)) t0++;
                    while (t1 > t0 && isspace((unsigned char)t1[-1])) t1--;
                    int http = (t1 - t0 >= 7 && strncasecmp(t0, "http://", 7) == 0) ||
                               (t1 - t0 >= 8 && strncasecmp(t0, "https://", 8) == 0);
                    if (keep_link_targets && http) {
                        if ((size_t)(l1 - l0) == (size_t)(t1 - t0) && memcmp(l0, t0, (size_t)(l1 - l0)) == 0) {
                            sb_put(&out, t0, (size_t)(t1 - t0));
                        } else {
                            sb_put(&out, l0, (size_t)(l1 - l0));
                            sb_putc(&out, '\n');
                            sb_put(&out, t0, (size_t)(t1 - t0));
                        }
                    } else {
                        sb_put(&out, p + 1, (size_t)(close_br - (p + 1)));   /* group 1, untrimmed */
                    }
                    p = close_par + 1;
                    continue;
                }
            }
        }
        sb_putc(&out, *p++);
    }
    return out.p;
}

/* \n{3,} -> "\n\n" */
static char *rule_squeeze(const char *s) {
    sb_t out = {NULL, 0, 0};
    if (!sb_put(&out, "", 0)) return NULL;
    const char *p = s;
    while (*p) {
        if (*p == '\n') {
            size_t run = 0;
            while (p[run] == '\n') run++;
            if (run >= 3) { sb_put(&out, "\n\n", 2); p += run; continue; }
            sb_put(&out, p, run);
            p += run;
            continue;
        }
        sb_putc(&out, *p++);
    }
    return out.p;
}

/* Python's str.strip() on the result: all 29 whitespace code points. */
#include "py_whitespace.h"

char *strip_markdown_py(const char *text, int keep_link_targets) {
    if (!text) return strdup("");
    char *cur = strdup(text);
    if (!cur) return NULL;

    struct { const char *open, *close; size_t olen, clen; } pairs[] = {
        {"**", "**", 2, 2},
        {"*",  "*",  1, 1},
    };
    for (size_t i = 0; i < sizeof pairs / sizeof pairs[0]; i++) {
        char *next = rule_pair(cur, pairs[i].open, pairs[i].olen, pairs[i].close, pairs[i].clen);
        free(cur);
        if (!next) return NULL;
        cur = next;
    }
    { char *n = rule_underscore(cur, 2); free(cur); cur = n; if (!cur) return NULL; }   /* __ first */
    { char *n = rule_underscore(cur, 1); free(cur); cur = n; if (!cur) return NULL; }   /* then _   */
    { char *n = rule_fence(cur); free(cur); cur = n; if (!cur) return NULL; }
    { char *n = rule_pair(cur, "`", 1, "`", 1); free(cur); cur = n; if (!cur) return NULL; }
    { char *n = rule_headings(cur); free(cur); cur = n; if (!cur) return NULL; }
    { char *n = rule_links(cur, keep_link_targets); free(cur); cur = n; if (!cur) return NULL; }
    { char *n = rule_squeeze(cur); free(cur); cur = n; if (!cur) return NULL; }

    {
        const char *b = NULL, *e = NULL;
        py_strip_bounds(cur, &b, &e);
        size_t n = (size_t)(e - b);
        char *out = malloc(n + 1);
        if (!out) { free(cur); return NULL; }
        memcpy(out, b, n);
        out[n] = '\0';
        free(cur);
        return out;
    }
}
