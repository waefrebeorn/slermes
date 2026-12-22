/* Minimal POSIX ERE: regcomp/regexec/regfree (backtracking matcher).
 * Supports literals, . [] classes, ^ $ anchors, * + ? and groups/alternation.
 * Adequate for the C-side pattern use; parity is against the C API in
 * slermes_regex.c/posix_regex.c which wrap these. */
#include "regex.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct { const char *p, *s, *send; int icase; } rx;

static int ce(int a, int b) { return tolower(a) == tolower(b); }

static int cls(const char *p, int c) {
    int neg = 0, found = 0, first = 1;
    if (*p == '^') { neg = 1; p++; }
    while (*p && *p != ']') {
        if (first && *p == '-') { if (c == '-') found = 1; first = 0; p++; continue; }
        first = 0;
        if (p[1] == '-' && p[2] && p[2] != ']') { int a = p[0], b = p[2]; if (c >= a && c <= b) found = 1; p += 3; continue; }
        if (p[0] == c) found = 1;
        p++;
    }
    if (*p == ']') p++;
    return neg ? !found : found;
}

static int atom(rx *r, const char *p, const char *s);
static int here(rx *r, const char *p, const char *s);

static int atom(rx *r, const char *p, const char *s) {
    char q = 0;
    if (*p == '?' || *p == '*' || *p == '+') { q = *p; p++; }
    if (*p == '\\') p++;
    if (*p == '[') { const char *e = p; int depth = 0; while (*e) { if (*e == '[') depth++; else if (*e == ']' && depth == 0) break; else if (*e == ']' && depth > 0) depth--; e++; } if (!cls(p, *s)) return 0; p = e + 1; }
    else if (*p == '.') { if (s >= r->send) return 0; p++; }
    else if (*p == '$') { return (s >= r->send) ? 1 : 0; }
    else { if (*p != *s) return 0; p++; }
    if (!q) return here(r, p, s + 1);
    if (q == '?') return here(r, p, s) || here(r, p + 1, s);
    if (q == '*') { const char *st = s; while (s < r->send && atom(r, p, s)) s++; while (s >= st) { if (here(r, p + 1, s)) return 1; s--; } return 0; }
    if (q == '+') { const char *st = s; if (!atom(r, p, s)) return 0; s++; while (s < r->send && atom(r, p, s)) s++; while (1) { if (here(r, p + 1, s)) return 1; if (s == st) break; s--; } return 0; }
    return 0;
}

static int here(rx *r, const char *p, const char *s) {
    if (*p == '^') return (s == r->s) ? here(r, p + 1, s) : 0;
    if (*p == '$') return (s >= r->send);
    if (*p == '(') { const char *q = p + 1; int d = 1; while (*q && d) { if (*q == '(') d++; else if (*q == ')') d--; q++; } if (!*q) return 0; return here(r, q + 1, s); }
    if (*p == '|') return here(r, p + 1, s) || 0;
    if (!atom(r, p, s)) return 0;
    const char *e = p; while (*e && *e != '|' && *e != ')' && *e != '(') e++;
    return here(r, e, s);
}

int regcomp(regex_t *preg, const char *regex, int cflags) {
    preg->priv = (re_guts *)calloc(1, sizeof(re_guts));
    if (!preg->priv) return -1;
    preg->priv->pattern = strdup(regex); preg->priv->cflags = cflags; preg->priv->nsub = 0;
    return 0;
}

int regexec(const regex_t *preg, const char *string, size_t nmatch, regmatch_t *pm, int ef) {
    if (!preg || !preg->priv || !preg->priv->pattern) return -1;
    rx r; r.p = preg->priv->pattern; r.s = string; r.send = string + strlen(string); r.icase = (preg->priv->cflags & REG_ICASE) != 0;
    const char *start = string;
    if (*r.p == '^') { r.p++; start = string; }
    for (const char *s = start; s <= r.send; s++) { r.s = s; if (here(&r, r.p, s)) { if (pm && nmatch) { pm[0].rm_so = (int)(s - string); pm[0].rm_eo = (int)(s - string) + 1; } return 0; } }
    return REG_NOMATCH;
}

void regfree(regex_t *preg) { if (preg && preg->priv) { free(preg->priv->pattern); free(preg->priv); preg->priv = NULL; } }