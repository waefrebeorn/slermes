/*
 * slermes_regex.c -- C regex convenience wrapper (J16: Python re port).
 * Wraps POSIX regex with simple match/search/replace API.
 */
#define _POSIX_C_SOURCE 200809L
#include "slermes_regex.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>

#define REGEX_MAX_NAMES_MAX 32

struct hregex {
    regex_t native;
    int     flags;
    int     group_count;                    /* capture groups (excluding group 0) */
    char   *names[REGEX_MAX_NAMES_MAX];     /* named groups: name -> index+1      */
    int     name_count;
};

/* Count opening capture groups in the pattern, skipping escaped parens,
 * non-capturing "(?..." constructs and bracket expressions. Also record
 * (?P<name>...) names in declaration order (group index = order of ALL
 * capturing groups). */
static void scan_pattern(const char *pattern, struct hregex *re) {
    bool in_bracket = false;
    for (const char *p = pattern; *p; p++) {
        if (*p == '\\' && p[1]) { p++; continue; }
        if (in_bracket) { if (*p == ']') in_bracket = false; continue; }
        if (*p == '[') { in_bracket = true; continue; }
        if (*p == '(' ) {
            if (p[1] == '?') {
                /* "(?P<name>...)" captures; other "(?..." forms do not.
                 * Layout here is p[0]='(', p[1]='?', p[2]='P'|'<'. */
                if (p[2] == 'P' && p[3] == '<') {
                    const char *n = p + 4;
                    if (re->group_count + 1 < REGEX_MAX_GROUPS) {
                        re->group_count++;   /* this construct DOES capture */
                        const char *close = strchr(n, '>');
                        if (close && re->name_count < REGEX_MAX_NAMES_MAX) {
                            size_t len = (size_t)(close - n);
                            re->names[re->name_count] = (char *)malloc(len + 1);
                            if (re->names[re->name_count]) {
                                memcpy(re->names[re->name_count], n, len);
                                re->names[re->name_count][len] = '\0';
                                re->name_count++;
                            }
                        }
                    }
                }
                /* skip to end of the (?...) construct head */
                while (*p && *p != ')' && *p != '(') p++;
                if (!*p) break;
                continue;
            }
            re->group_count++;
        }
    }
}

hregex_t *regex_compile(const char *pattern, int flags) {
    if (!pattern || !pattern[0]) return NULL;
    hregex_t *re = (hregex_t *)calloc(1, sizeof(hregex_t));
    if (!re) return NULL;
    int cflags = REG_EXTENDED;
    if (flags & REGEX_FLAG_ICASE)     cflags |= REG_ICASE;
    if (flags & REGEX_FLAG_MULTILINE) cflags |= REG_NEWLINE;
    scan_pattern(pattern, re);
    /* POSIX regcomp rejects Python-only "(?P<name>" syntax — strip the
     * naming decoration so named groups compile as plain capture groups
     * with the same indices. */
    size_t plen = strlen(pattern);
    /* Worst case: each 2-char "\X" escape expands to at most 11 chars
     * ([[:space:]] etc.), so over-allocate generously. */
    char *clean = (char *)malloc(plen * 12 + 16);
    if (!clean) { free(re); return NULL; }
    size_t o = 0;
    int in_class = 0;   /* inside a bracket expression: \d \s \w emit members bare */
    /* NOTE: no i++ clause — every path advances `i` itself (a continue
     * after consuming an escape pair would otherwise skip the char that
     * follows, e.g. the "*" in "\s*"). */
    for (size_t i = 0; i < plen;) {
        if (pattern[i] == '\\' && i + 1 < plen) {
            /* Translate Perl-class escapes POSIX ERE doesn't know (\d \D
             * \s \S \w \W) so patterns ported from Python re actually match
             * — regcomp accepts them silently but they don't mean classes. */
            char c2 = pattern[i + 1];
            /* \d \s \w expand to a whole CLASS, which cannot be nested. Inside an
             * existing class (e.g. the ported "available_tokens[:\s]+(\d+)") the
             * members have to be emitted BARE, otherwise the pattern becomes
             * "[:[ ...]]" and matches nothing at all. */
            if (c2 == 'd' || c2 == 'D') {
                if (!in_class) { clean[o++] = '['; if (c2 == 'D') clean[o++] = '^'; }
                clean[o++] = '0'; clean[o++] = '-'; clean[o++] = '9';
                if (!in_class) clean[o++] = ']';
                i += 2; continue;
            }
            if (c2 == 's' || c2 == 'S') {
                /* NOT [[:space:]]: see the note in posix_regex.c -- that parser had no
                 * POSIX-class support, so "[[:space:]]" meant the literal characters
                 * [ : s p a c e. Emit the six whitespace characters explicitly. */
                if (!in_class) { clean[o++] = '['; if (c2 == 'S') clean[o++] = '^'; }
                clean[o++] = ' '; clean[o++] = 9; clean[o++] = 10; clean[o++] = 13; clean[o++] = 12; clean[o++] = 11;
                if (!in_class) clean[o++] = ']';
                i += 2; continue;
            }
            if (c2 == 'w' || c2 == 'W') {
                if (!in_class) { clean[o++] = '['; if (c2 == 'W') clean[o++] = '^'; }
                clean[o++] = 'A'; clean[o++] = '-'; clean[o++] = 'Z';
                clean[o++] = 'a'; clean[o++] = '-'; clean[o++] = 'z';
                clean[o++] = '0'; clean[o++] = '-'; clean[o++] = '9';
                clean[o++] = '_';
                if (!in_class) clean[o++] = ']';
                i += 2; continue;
            }
            /* copy the escape pair and advance PAST both chars — a bare
             * `continue` here would re-read the escaped char as a literal
             * on the next iteration (e.g. "\$" became "\$$", which made
             * glibc reject patterns like exfil_curl with "Unmatched {"). */
            clean[o++] = pattern[i]; clean[o++] = pattern[i + 1];
            i += 2;
            continue;
        }
        if (pattern[i] == '(' && pattern[i + 1] == '?' &&
            (pattern[i+2] == 'P' || pattern[i+2] == '<')) {
            clean[o++] = '(';
            i += 2;                       /* consume "?P" or "?<" */
            if (pattern[i] == 'P') i++;   /* skip P before < */
            while (i < plen && pattern[i] != '>') i++;  /* skip name */
            i++;                          /* consume '>' — otherwise it leaks
                                             into the ERE as a literal (e.g.
                                             "(?P<w>[a-z]+)" became "(w>[a-z]+)"
                                             and matched nothing). */
            continue;
        }
        if (pattern[i] == '[') in_class = 1;
        else if (pattern[i] == ']') in_class = 0;
        clean[o++] = pattern[i];
        i++;
    }
    clean[o] = '\0';
    int err = regcomp(&re->native, clean, cflags);
    free(clean);
    if (err != 0) {
        regex_free(re);
        return NULL;
    }
    re->flags = flags;
    return re;
}

/* Fill a match result from a successful regexec over `str`. */
static regex_match_t *fill_match(hregex_t *re, const char *str) {
    regex_match_t *m = (regex_match_t *)calloc(1, sizeof(regex_match_t));
    if (!m) return NULL;
    regmatch_t pmatch[REGEX_MAX_GROUPS];
    int err = regexec(&re->native, str, REGEX_MAX_GROUPS, pmatch, 0);
    if (err != 0) { m->matched = false; return m; }
    m->matched = true;
    m->group_count = re ? re->group_count : 0;
    for (int i = 0; i < REGEX_MAX_GROUPS; i++) {
        m->start[i] = pmatch[i].rm_so;
        m->end[i]   = pmatch[i].rm_eo;
        if (pmatch[i].rm_so >= 0) {
            size_t len = (size_t)(pmatch[i].rm_eo - pmatch[i].rm_so);
            m->groups[i] = (char *)malloc(len + 1);
            if (m->groups[i]) {
                memcpy(m->groups[i], str + pmatch[i].rm_so, len);
                m->groups[i][len] = '\0';
            }
        }
    }
    return m;
}

/* Python re.match anchors at position 0; re.search does not. fill_match() has SEARCH semantics, so until now
 * both entry points behaved like re.search and re.match was simply never implemented -- measured: pattern
 * 'abc' against 'xabc' returned a match where Python returns None, same for '[0-9]+' against 'a12'.
 * That matters wherever a port uses regex_match as a validation gate ("must start with ./", hostname or
 * prefix checks): a substring match silently accepts input the Python original rejects.
 * Rejecting a non-zero start is the whole difference, and it keeps group numbering intact -- rewriting the
 * pattern as "^..." would not, since alternation binds looser than concatenation ('a|b' -> '^a|b' is wrong)
 * and wrapping it in a group would shift every group index callers rely on. */
regex_match_t *regex_match(hregex_t *re, const char *str) {
    if (!re || !str) return NULL;
    regex_match_t *m = fill_match(re, str);
    if (!m) return NULL;
    if (m->matched && m->start[0] != 0) {
        m->matched = false;
        for (int i = 0; i < REGEX_MAX_GROUPS; i++) {
            free(m->groups[i]);
            m->groups[i] = NULL;
            m->start[i] = -1;
            m->end[i] = -1;
        }
    }
    return m;
}

regex_match_t *regex_search(hregex_t *re, const char *str) {
    if (!re || !str) return NULL;
    return fill_match(re, str);
}

/* Expand "$N" backreferences in `replacement` given match offsets.
 * Appends to a dynamically grown buffer. Returns 0 on success. */
typedef struct { char *buf; size_t len, cap; } sbuf_t;

static int sbuf_reserve(sbuf_t *s, size_t need) {
    if (s->len + need + 1 <= s->cap) return 0;
    size_t ncap = s->cap ? s->cap * 2 : 256;
    while (ncap < s->len + need + 1) ncap *= 2;
    char *nb = (char *)realloc(s->buf, ncap);
    if (!nb) return -1;
    s->buf = nb; s->cap = ncap;
    return 0;
}

static void sbuf_append(sbuf_t *s, const char *data, size_t n) {
    if (sbuf_reserve(s, n) != 0) return;
    memcpy(s->buf + s->len, data, n);
    s->len += n;
    s->buf[s->len] = '\0';
}

/* Expand replacement for match spanning [ms,me), using group offsets gm. */
static void expand_replacement(sbuf_t *out, const char *replacement,
                               const char *str,
                               const regmatch_t *pmatch) {
    size_t rl = strlen(replacement);
    for (size_t i = 0; i < rl; i++) {
        if (replacement[i] == '$' && i + 1 < rl) {
            /* accept $1..$15 (two digits max, value < REGEX_MAX_GROUPS) */
            int g = -1, width = 0;
            if (replacement[i+1] >= '0' && replacement[i+1] <= '9') {
                g = replacement[i+1] - '0'; width = 1;
                if (i + 2 < rl && replacement[i+2] >= '0' && replacement[i+2] <= '9') {
                    int g2 = g * 10 + (replacement[i+2] - '0');
                    if (g2 < REGEX_MAX_GROUPS) { g = g2; width = 2; }
                }
            }
            if (g >= 0) {
                if (pmatch[g].rm_so >= 0)
                    sbuf_append(out, str + pmatch[g].rm_so,
                                (size_t)(pmatch[g].rm_eo - pmatch[g].rm_so));
                i += (size_t)width;
                continue;
            }
        }
        sbuf_append(out, replacement + i, 1);
    }
}

char *regex_replace_n(hregex_t *re, const char *str, const char *replacement,
                      int max_count) {
    if (!re || !str) return NULL;
    if (!replacement) replacement = "";
    sbuf_t out = {0};
    size_t slen = strlen(str);
    size_t pos = 0;
    int done = 0;
    regmatch_t pmatch[REGEX_MAX_GROUPS];

    while (max_count <= 0 || done < max_count) {
        int eflags = 0;
        if (regexec(&re->native, str + pos, REGEX_MAX_GROUPS, pmatch, eflags) != 0)
            break;
        int ms = (int)(pmatch[0].rm_so);
        int me = (int)(pmatch[0].rm_eo);
        if (ms < 0) break;
        /* copy unmatched prefix */
        sbuf_append(&out, str + pos, (size_t)ms);
        /* adjust group offsets to absolute positions for expansion */
        regmatch_t abs[REGEX_MAX_GROUPS];
        for (int i = 0; i < REGEX_MAX_GROUPS; i++) {
            if (pmatch[i].rm_so >= 0) {
                abs[i].rm_so = pmatch[i].rm_so + (regoff_t)pos;
                abs[i].rm_eo = pmatch[i].rm_eo + (regoff_t)pos;
            } else { abs[i].rm_so = abs[i].rm_eo = -1; }
        }
        expand_replacement(&out, replacement, str, abs);
        done++;
        if (me == ms) {
            /* zero-width match: copy one char and advance (Python semantics) */
            if (pos + (size_t)me < slen)
                sbuf_append(&out, str + pos + me, 1);
            else
                break;
            pos += (size_t)me + 1;
        } else {
            pos += (size_t)me;
        }
        if (pos > slen) break;
    }
    if (!out.buf) {
        if (sbuf_reserve(&out, 0) != 0) return NULL;
        out.buf[0] = '\0';
    }
    sbuf_append(&out, str + pos, slen - pos);
    return out.buf ? out.buf : strdup(str);
}

char *regex_replace(hregex_t *re, const char *str, const char *replacement) {
    /* Legacy contract preserved: NULL replacement passes the string through.
     * Python re.sub default count=0 replaces ALL occurrences — new code
     * wanting that should call regex_replace_n(..., count=0). */
    if (!str) return NULL;
    if (!replacement) return strdup(str);
    return regex_replace_n(re, str, replacement, 1);
}

int regex_findall(hregex_t *re, const char *str, char **out, int out_max) {
    if (!re || !str || !out || out_max <= 0) return 0;
    size_t slen = strlen(str);
    size_t pos = 0;
    int count = 0;
    regmatch_t pmatch[REGEX_MAX_GROUPS];
    while (count < out_max) {
        if (regexec(&re->native, str + pos, 1, pmatch, 0) != 0) break;
        if (pmatch[0].rm_so < 0) break;
        size_t ms = (size_t)pmatch[0].rm_so, me = (size_t)pmatch[0].rm_eo;
        size_t len = me - ms;
        out[count] = (char *)malloc(len + 1);
        if (out[count]) {
            memcpy(out[count], str + pos + ms, len);
            out[count][len] = '\0';
        }
        count++;
        if (me == ms) {
            if (pos + me >= slen) break;
            pos += me + 1;
        } else {
            pos += me;
        }
        if (pos > slen) break;
    }
    return count;
}

int regex_split(hregex_t *re, const char *str, int maxsplit,
                char **out, int out_max) {
    if (!re || !str || !out || out_max <= 0) return 0;
    size_t slen = strlen(str);
    size_t pos = 0;      /* search cursor */
    size_t last = 0;     /* start of the pending segment */
    int count = 0;
    int splits = 0;
    int ngroups = regex_group_count(re);
    regmatch_t pmatch[REGEX_MAX_GROUPS];
    /* Python re.split semantics (3.7+): each match appends the pending
     * segment [last, match_start) plus its captured groups ("" for
     * non-participating); a zero-width match leaves `last` at the match end
     * while advancing the search cursor past one character — except at
     * end-of-string, where the remainder becomes "". */
    while (count < out_max) {
        int stop = (maxsplit >= 0 && splits >= maxsplit);
        if (!stop &&
            regexec(&re->native, str + pos, ngroups + 1, pmatch, 0) == 0 &&
            pmatch[0].rm_so >= 0) {
            size_t mstart = pos + (size_t)pmatch[0].rm_so;
            size_t mend   = pos + (size_t)pmatch[0].rm_eo;
            size_t seg_len = (mstart >= last) ? (mstart - last) : 0;
            if (count < out_max) {
                out[count] = (char *)malloc(seg_len + 1);
                if (out[count]) {
                    memcpy(out[count], str + last, seg_len);
                    out[count][seg_len] = '\0';
                }
                count++;
            }
            for (int g = 1; g <= ngroups && count < out_max; g++) {
                const char *gtxt = "";
                char *gbuf = NULL;
                if (pmatch[g].rm_so >= 0) {
                    size_t gl = (size_t)(pmatch[g].rm_eo - pmatch[g].rm_so);
                    gbuf = (char *)malloc(gl + 1);
                    memcpy(gbuf, str + pos + pmatch[g].rm_so, gl);
                    gbuf[gl] = '\0';
                    gtxt = gbuf;
                }
                out[count++] = strdup(gtxt);
                free(gbuf);
            }
            splits++;
            if (mend == mstart) {
                if (mend >= slen) { last = slen + 1; break; }  /* trailing "" */
                last = mend;
                pos = mend + 1;
            } else {
                last = pos = mend;
            }
        } else {
            break;
        }
    }
    if (count < out_max) {
        const char *rem = (last <= slen) ? str + last : str + slen;
        out[count++] = strdup(rem);
    }
    return count;
}

void regex_split_free(char **fields, int count) {
    if (!fields) return;
    for (int i = 0; i < count; i++) free(fields[i]);
}

int regex_group_count(hregex_t *re) {
    return re ? re->group_count : 0;
}

int regex_group_index(hregex_t *re, const char *name) {
    if (!re || !name) return -1;
    for (int i = 0; i < re->name_count; i++)
        if (strcmp(re->names[i], name) == 0) return i + 1; /* group 0 = whole */
    return -1;
}

void regex_free(hregex_t *re) {
    if (!re) return;
    regfree(&re->native);
    for (int i = 0; i < re->name_count; i++) free(re->names[i]);
    free(re);
}

void regex_match_free(regex_match_t *m) {
    if (!m) return;
    for (int i = 0; i < REGEX_MAX_GROUPS; i++) free(m->groups[i]);
    free(m);
}

char *regex_extract(const char *pattern, const char *str, int group) {
    if (!pattern || !str) return NULL;
    hregex_t *re = regex_compile(pattern, 0);
    if (!re) return NULL;
    regex_match_t *m = regex_search(re, str);
    char *result = NULL;
    if (m && m->matched && group >= 0 && group < REGEX_MAX_GROUPS && m->groups[group])
        result = strdup(m->groups[group]);
    regex_match_free(m);
    regex_free(re);
    return result;
}
