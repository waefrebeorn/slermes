/*
 * verification_evidence.c — Coding verification evidence ledger (faithful C11
 * port of agent/verification_evidence.py). See verification_evidence.h.
 */

#include "verification_evidence.h"
#include "hermes_json.h"
#include "hermes_util_str.h"
#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <ctype.h>
extern void hermes_temp_dir(char *buf, size_t sz);
static const char *slermes_tmp_fallback(void) { static char buf[1024]; hermes_temp_dir(buf, sizeof buf); return buf; }

const char *VERIFY_AD_HOC_PREFIXES[VERIFY_AD_HOC_PREFIX_COUNT] = {
    "hermes-verify-", "hermes-ad-hoc-"
};

/* ── helpers ────────────────────────────────────────────────────── */

static char *xstrdup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* Minimal POSIX-shell tokenizer (shlex.split-equivalent for typical commands):
 * splits on whitespace, honours single/double quotes and backslash escapes,
 * drops comments (#), and joins continuation lines. Returns an array of
 * malloc'd tokens (NULL-terminated) and count via out_n. */
static char **shell_tokenize(const char *s, int *out_n) {
    char **toks = NULL;
    int cap = 0, n = 0;
    char *buf = (char *)malloc(strlen(s) + 1);
    if (!buf) { *out_n = 0; return NULL; }
    /* cppcheck (memleakOnRealloc): both growth sites assigned realloc straight back, so a failed resize
     * lost the array and the next `toks[n++]` wrote through NULL, leaking every token collected so far.
     * This unwind is used by both. */
#define VE_TOKENIZE_UNWIND() do { for (int _k = 0; _k < n; _k++) free(toks[_k]); free(toks); free(buf); *out_n = 0; return NULL; } while (0)
    int bi = 0;
    int i = 0, L = (int)strlen(s);
    int in_sq = 0, in_dq = 0, escaped = 0;
    while (i <= L) {
        char c = (i < L) ? s[i] : '\0';
        if (escaped) {
            buf[bi++] = c; escaped = 0; i++; continue;
        }
        if (c == '\\' && !in_sq) { escaped = 1; i++; continue; }
        if (c == '\'' && !in_dq) { in_sq = !in_sq; i++; continue; }
        if (c == '"' && !in_sq) { in_dq = !in_dq; i++; continue; }
        if (!in_sq && !in_dq && (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\0')) {
            if (bi > 0) {
                buf[bi] = '\0';
                if (n >= cap) {
                    int ncap = cap ? cap * 2 : 8;
                    char **grown = (char **)realloc(toks, (size_t)ncap * sizeof(char *));
                    if (!grown) VE_TOKENIZE_UNWIND();
                    toks = grown; cap = ncap;
                }
                toks[n++] = xstrdup(buf);
                bi = 0;
            }
            i++; continue;
        }
        buf[bi++] = c; i++;
    }
    if (n >= cap) {
        int ncap = n + 1;
        char **grown = (char **)realloc(toks, (size_t)ncap * sizeof(char *));
        if (!grown) VE_TOKENIZE_UNWIND();
        toks = grown; cap = ncap;
    }
    toks[n] = NULL;
    *out_n = n;
    free(buf);
#undef VE_TOKENIZE_UNWIND
    return toks;
}

static void free_tokens(char **toks, int n) {
    if (!toks) return;
    for (int i = 0; i < n; i++) free(toks[i]);
    free(toks);
}

/* Split a command into segments on && / || / ; then tokenize each. */
char ***verify_split_segments(const char *command, int *out_count, int **out_lens) {
    char ***segs = NULL;
    int cap = 0, n = 0;
    /* segment split regex: \s*(?:&&|\|\|;)\s* — implement manually */
    char *work = xstrdup(command ? command : "");
    if (!work) { *out_count = 0; *out_lens = NULL; return NULL; }
    /* strip leading/trailing space */
    char *p = work;
    int L = (int)strlen(p);
    /* split into raw segments */
    int si = 0;
    while (si <= L) {
        int seg_start = si;
        int seg_end = si;
        /* find next separator */
        int j = si;
        while (j < L) {
            if ((p[j]=='&'&&p[j+1]=='&') || (p[j]=='|'&&p[j+1]=='|') || p[j]==';') break;
            j++;
        }
        seg_end = j;
        /* trim whitespace around segment */
        while (seg_start < seg_end && isspace((unsigned char)p[seg_start])) seg_start++;
        while (seg_end > seg_start && isspace((unsigned char)p[seg_end-1])) seg_end--;
        if (seg_end > seg_start) {
            char tmp = p[seg_end]; p[seg_end] = '\0';
            int tn; char **toks = shell_tokenize(p + seg_start, &tn);
            p[seg_end] = tmp;
            if (toks && tn > 0) {
                if (n >= cap) {
                    int ncap = cap ? cap * 2 : 8;
                    char ***grown = (char ***)realloc(segs, (size_t)ncap * sizeof(char **));
                    /* cppcheck memleakOnRealloc: a failed resize lost the array and the next line wrote
                     * through NULL, leaking the segments already collected and this token list. */
                    if (!grown) {
                        free_tokens(toks, tn);
                        for (int k = 0; k < n; k++) {
                            int cnt = 0;
                            while (segs[k][cnt]) cnt++;
                            free_tokens(segs[k], cnt);
                        }
                        free(segs);
                        free(work);
                        *out_count = 0; *out_lens = NULL;
                        return NULL;
                    }
                    segs = grown; cap = ncap;
                }
                segs[n] = toks; n++;
            } else free_tokens(toks, tn);
        }
        if (j >= L) break;
        /* skip separator (+ following spaces) */
        if (p[j]=='&'||p[j]=='|') j += 2; else j += 1;
        si = j;
    }
    free(work);
    /* build lens array */
    int *lens = (int *)malloc((size_t)(n>0?n:1) * sizeof(int));
    for (int k = 0; k < n; k++) {
        int c = 0; while (segs[k][c]) c++;
        lens[k] = c;
    }
    *out_count = n;
    *out_lens = lens;
    return segs;
}

void verify_free_segments(char ***segments, int count, int *lens) {
    if (segments) {
        for (int i = 0; i < count; i++) {
            int c = 0; if (segments[i]) { while (segments[i][c]) c++; free_tokens(segments[i], c); }
        }
        free(segments);
    }
    free(lens);
}

/* PoP: verify_clean_token @ agent/verification_evidence.py:_clean_token */
char *verify_clean_token(const char *token) {
    char *s = xstrdup(token ? token : "");
    if (!s) return NULL;
    while (s[0] == '.' && s[1] == '/') memmove(s, s+2, strlen(s+2)+1);
    return s;
}

/* Faithful CPython shlex.split(posix=True) for _canonical_tokens:
 * whitespace split, backslash escapes outside quotes, single
 * quotes literal, double quotes with backslash special only
 * before $ ` " \ newline. NULL (out_n=0) on ValueError paths
 * (unbalanced quote, trailing backslash). No comments. */
static char **ve_shlex_posix_tokens(const char *s, int *out_n) {
    char **toks = NULL;
    int cap = 0, n = 0;
    char *buf = (char *)malloc(strlen(s) + 1);
    if (!buf) { *out_n = 0; return NULL; }
    size_t bi = 0;
    int started = 0;
    const char *p = s;
    int fail = 0;
#define VE_PUSH_TOK() do { \
        if (n >= cap) { int nc_ = cap ? cap * 2 : 8; \
            char **g_ = (char **)realloc(toks, (size_t)nc_ * sizeof(char *)); \
            if (!g_) { fail = 1; break; } toks = g_; cap = nc_; } \
        buf[bi] = '\0'; toks[n++] = xstrdup(buf); bi = 0; started = 0; } while (0)
    while (*p && !fail) {
        char c = *p;
        if (c == ' ' || c == 9 || c == 13 || c == 10) {
            if (started) VE_PUSH_TOK();
            p++;
            continue;
        }
        if (c == 92) {
            if (!p[1]) { fail = 1; break; }
            buf[bi++] = p[1];
            started = 1;
            p += 2;
            continue;
        }
        if (c == '\'') {
            started = 1;
            p++;
            int closed = 0;
            while (*p) {
                if (*p == '\'') { closed = 1; p++; break; }
                buf[bi++] = *p++;
            }
            if (!closed) fail = 1;
            continue;
        }
        if (c == '"') {
            started = 1;
            p++;
            int closed = 0;
            while (*p) {
                if (*p == 92 && p[1]) {
                    char nx = p[1];
                    if (nx == '$' || nx == '`' || nx == '"' || nx == 92) {
                        buf[bi++] = nx;
                        p += 2;
                        continue;
                    }
                    if (nx == 10) { p += 2; continue; }
                    buf[bi++] = *p++;
                    continue;
                }
                if (*p == '"') { closed = 1; p++; break; }
                buf[bi++] = *p++;
            }
            if (!closed) fail = 1;
            continue;
        }
        buf[bi++] = c;
        started = 1;
        p++;
    }
    if (!fail && started) VE_PUSH_TOK();
#undef VE_PUSH_TOK
    free(buf);
    if (fail) {
        for (int i = 0; i < n; i++) free(toks[i]);
        free(toks);
        *out_n = 0;
        return NULL;
    }
    *out_n = n;
    return toks;
}

/* PoP: verify_canonical_tokens @ agent/verification_evidence.py:_canonical_tokens
 * Python: [re.sub(r"^(?:\./)+", "", t.strip()) for t in shlex.split(canonical) if t]
 * ValueError (unbalanced) -> []. The `if t` filter sees the RAW
 * token; a token cleaning to "" is kept. */
char **verify_canonical_tokens(const char *canonical, int *out_count) {
    *out_count = 0;
    if (!canonical) return NULL;
    int n;
    char **raw = ve_shlex_posix_tokens(canonical, &n);
    if (!raw) return NULL;   /* ValueError -> [] */
    char **out = NULL;
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (raw[i][0] == '\0') continue;
        /* t.strip() then remove leading ./ groups */
        const char *t = raw[i];
        while (*t == ' ' || *t == 9 || *t == 10 || *t == 13 || *t == 11 || *t == 12) t++;
        size_t len = strlen(t);
        while (len > 0 && (t[len-1] == ' ' || t[len-1] == 9 || t[len-1] == 10 ||
                           t[len-1] == 13 || t[len-1] == 11 || t[len-1] == 12)) len--;
        while (len >= 2 && t[0] == '.' && t[1] == '/') { t += 2; len -= 2; }
        char *ct = (char *)malloc(len + 1);
        if (!ct) {
            for (int k = 0; k < m; k++) free(out[k]);
            free(out);
            free_tokens(raw, n);
            *out_count = 0;
            return NULL;
        }
        memcpy(ct, t, len);
        ct[len] = '\0';
        {
            char **grown = (char **)realloc(out, (size_t)(m + 1) * sizeof(char *));
            if (!grown) {
                free(ct);
                for (int k = 0; k < m; k++) free(out[k]);
                free(out);
                free_tokens(raw, n);
                *out_count = 0;
                return NULL;
            }
            out = grown;
        }
        out[m++] = ct;
    }
    free_tokens(raw, n);
    *out_count = m;
    return out;
}

/* PoP: verify_strip_command_prefix @ agent/verification_evidence.py:_strip_command_prefix
 * env assignments, command/time/noglob, and status-preserving
 * wrappers (timeout/nice/nohup/stdbuf) with their options and,
 * for timeout, a duration argument. */
static int ve_wrapper_width(const char *token, const char *const *flags, int nf,
                            const char *const *valued, int nv) {
    for (int k = 0; k < nf; k++)
        if (strcmp(token, flags[k]) == 0) return 1;
    for (int k = 0; k < nv; k++)
        if (strcmp(token, valued[k]) == 0) return 2;
    for (int k = 0; k < nv; k++) {
        const char *v = valued[k];
        if (v[0] == '-' && v[1] == '-') {
            size_t vl = strlen(v);
            if (strncmp(token, v, vl) == 0 && token[vl] == '=') return 1;
        } else if (strncmp(token, v, strlen(v)) == 0) {
            return 1;
        }
    }
    return 0;
}

static int ve_is_duration(const char *t) {
    const char *p = t;
    int digits = 0;
    while (*p >= '0' && *p <= '9') { p++; digits++; }
    if (!digits) return 0;
    if (*p == '.') {
        p++;
        int d2 = 0;
        while (*p >= '0' && *p <= '9') { p++; d2++; }
        if (!d2) return 0;
    }
    if (*p == 's' || *p == 'm' || *p == 'h' || *p == 'd') p++;
    return *p == '\0';
}

/* Returns child index or -1 when the wrapper does not run a child. */
static int ve_skip_wrapper(char **tokens, int n, int i) {
    static const char *timeout_flags[] = {"-p", "--preserve-status", "-f", "--foreground", "-v", "--verbose"};
    static const char *timeout_valued[] = {"-s", "--signal", "-k", "--kill-after"};
    static const char *nice_valued[] = {"-n", "--adjustment"};
    static const char *stdbuf_valued[] = {"-i", "-o", "-e", "--input", "--output", "--error"};
    const char *const *flags = NULL;
    const char *const *valued = NULL;
    int nf = 0, nv = 0;
    int is_timeout = strcmp(tokens[i], "timeout") == 0;
    if (is_timeout) { flags = timeout_flags; nf = 6; valued = timeout_valued; nv = 4; }
    else if (strcmp(tokens[i], "nice") == 0) { valued = nice_valued; nv = 2; }
    else if (strcmp(tokens[i], "nohup") == 0) { }
    else if (strcmp(tokens[i], "stdbuf") == 0) { valued = stdbuf_valued; nv = 6; }
    else return -1;
    i++;
    while (i < n && tokens[i][0] == '-' && tokens[i][0] != '\0' && strcmp(tokens[i], "--") != 0) {
        int w = ve_wrapper_width(tokens[i], flags, nf, valued, nv);
        if (!w) return -1;
        i += w;
    }
    if (i < n && strcmp(tokens[i], "--") == 0) i++;
    if (is_timeout) {
        if (i >= n || !ve_is_duration(tokens[i])) return -1;
        i++;
    }
    return i;
}

char **verify_strip_command_prefix(char **tokens, int n, int *out_n) {
    int start = 0;
    if (n > 0 && strcmp(tokens[0], "env") == 0) start = 1;
    while (start < n && strchr(tokens[start], '=') && tokens[start][0] != '-') start++;
    while (start < n) {
        if (strcmp(tokens[start], "command") == 0 ||
            strcmp(tokens[start], "time") == 0 ||
            strcmp(tokens[start], "noglob") == 0) {
            start++;
        } else {
            int child = ve_skip_wrapper(tokens, n, start);
            if (child < 0) break;
            start = child;
        }
    }
    *out_n = n - start;
    return tokens + start;
}

/* PoP: verify_equivalent_needles @ agent/verification_evidence.py:_equivalent_needles */
char ***verify_equivalent_needles(char **needle, int m, int *out_count, int **out_lens) {
    char ***out = NULL;
    int cap = 0, n = 0;
    int *lens = NULL;
    /* push a copy of `copy[0..cn)` as a new needle.
     * cppcheck (memleakOnRealloc x2 per use): the growth grew TWO arrays in one statement, so a failed
     * resize lost whichever block failed AND left a NULL that the next two lines wrote through, leaking
     * every needle already built. Grow through temporaries and unwind through the function's contract. */
    #define VE_NEEDLES_UNWIND() do { \
        for (int _k = 0; _k < n; _k++) { \
            for (int _j = 0; out[_k][_j]; _j++) free(out[_k][_j]); \
            free(out[_k]); \
        } \
        free(out); free(lens); *out_count = 0; if (out_lens) *out_lens = NULL; return NULL; \
    } while (0)
    #define PUSH_N(copy, cn) do { \
        if (n >= cap) { \
            int _ncap = cap ? cap*2 : 8; \
            char ***_nout = (char***)realloc(out, (size_t)_ncap*sizeof(char**)); \
            int *_nlens = (int*)realloc(lens, (size_t)_ncap*sizeof(int)); \
            if (!_nout || !_nlens) { \
                if (_nout) out = _nout; \
                if (_nlens) lens = _nlens; \
                VE_NEEDLES_UNWIND(); \
            } \
            out = _nout; lens = _nlens; cap = _ncap; \
        } \
        char **cp = (char**)malloc(((cn)+1)*sizeof(char*)); \
        if (!cp) VE_NEEDLES_UNWIND(); \
        for (int _i=0;_i<(cn);_i++) cp[_i]=xstrdup((copy)[_i]); \
        cp[cn]=NULL; \
        out[n]=cp; lens[n]=(cn); n++; \
    } while(0)

    PUSH_N(needle, m);
    if (m >= 3 && strcmp(needle[1], "run") == 0) {
        const char *pms[] = {"npm","pnpm","yarn","bun"};
        for (int i = 0; i < 4; i++) {
            if (strcmp(needle[0], pms[i]) == 0) {
                const char *pmcp[] = {needle[0], needle[2]};
                PUSH_N(pmcp, 2);
                break;
            }
        }
    }
    if (m == 1 && strchr(needle[0], '/')) {
        const char *a[] = {"bash", needle[0]}; PUSH_N(a, 2);
        const char *b[] = {"sh", needle[0]};   PUSH_N(b, 2);
    }
    if (m == 1 && strcmp(needle[0], "pytest") == 0) {
        const char *c[][3] = {
            {"python","-m","pytest"}, {"python3","-m","pytest"},
            {"uv","run","pytest"}, {"poetry","run","pytest"},
            {"pipenv","run","pytest"}};
        for (int i = 0; i < 5; i++) PUSH_N(c[i], 3);
    }
    #undef PUSH_N
    *out_count = n; *out_lens = lens;
    return out;
}

/* PoP: _normalize_tokens + _find_canonical_match @ agent/verification_evidence.py */
extern json_t *ve_split_shell_segments(const char *command, bool posix);
extern bool ve_segment_status_pub(const json_t *segments, long match_index, long exit_code, long *out);
static int ve_is_interpreter_token(const char *token);

static char *ve_interpreter_family(const char *token) {
    if (!ve_is_interpreter_token(token)) return NULL;
    const char *name = token;
    for (const char *p = token; *p; p++)
        if (*p == '/' || *p == 92) name = p + 1;
    while (name[0] == '.' && name[1] == '/') name += 2;
    char buf[256];
    snprintf(buf, sizeof(buf), "%s", name);
    size_t bl = strlen(buf);
    static const char *sufs[] = {".exe", ".bat", ".cmd"};
    for (int i = 0; i < 3; i++) {
        size_t sl = strlen(sufs[i]);
        if (bl >= sl) {
            int eq = 1;
            for (size_t k = 0; k < sl; k++) {
                char a = buf[bl - sl + k];
                if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
                if (a != sufs[i][k]) eq = 0;
            }
            if (eq) { buf[bl - sl] = '\0'; bl -= sl; break; }
        }
    }
    while (bl > 0 && ((buf[bl-1] >= '0' && buf[bl-1] <= '9') || buf[bl-1] == '.'))
        buf[--bl] = '\0';
    return xstrdup(strcmp(buf, "py") == 0 ? "python" : buf);
}

static int ve_is_harmless_flag(const char *t) {
    if (!t || t[0] != '-' || !t[1]) return 0;
    const char *p = t + 1;
    const char *q = p;
    while (*q && strchr("IBuEsSOd", *q)) q++;
    if (q > p && *q == '\0') return 1;
    if (p[0] == '3') {
        const char *r = p + 1;
        if (*r == '\0') return 1;
        if (*r == '.') {
            r++;
            int d = 0;
            while (*r >= '0' && *r <= '9') { r++; d++; }
            if (d && *r == '\0') return 1;
        }
        return 0;
    }
    if (p[0] == 'W' || p[0] == 'X') return 1;
    return 0;
}

static char **ve_normalize_tokens(char **tokens, int n, int *out_n) {
    char **out = malloc((size_t)(n > 0 ? n : 1) * sizeof(char *));
    int m = 0;
    int i = 0;
    while (i < n) {
        char *fam = ve_interpreter_family(tokens[i]);
        if (fam) {
            int is_py = strcmp(fam, "python") == 0;
            out[m++] = fam;
            i++;
            if (is_py) {
                while (i < n && ve_is_harmless_flag(tokens[i])) {
                    i += (strcmp(tokens[i], "-W") == 0 || strcmp(tokens[i], "-X") == 0) ? 2 : 1;
                }
            }
        } else {
            const char *t = tokens[i];
            while (t[0] == '.' && t[1] == '/') t += 2;
            out[m++] = xstrdup(t);
            i++;
        }
    }
    *out_n = m;
    return out;
}

verify_match_t *verify_find_canonical_match(const char *command,
                                            char **canonical_commands, int nc,
                                            int exit_code, int attributed) {
    json_t *segs = ve_split_shell_segments(command ? command : "", true);
    if (!segs || segs->type != JSON_ARRAY) { json_free(segs); return NULL; }
    size_t nseg = json_len(segs);
    verify_match_t *result = NULL;
    for (int ci = 0; ci < nc && !result; ci++) {
        int nl;
        char **needle = verify_canonical_tokens(canonical_commands[ci], &nl);
        if (!needle || nl == 0) { free_tokens(needle, nl); continue; }
        int eq_count; int *eq_lens;
        char ***eqs = verify_equivalent_needles(needle, nl, &eq_count, &eq_lens);
        for (size_t si = 0; si < nseg && !result; si++) {
            const json_t *seg = json_get(segs, si);
            const json_t *toks = seg ? json_obj_get(seg, "tokens") : NULL;
            int tn0 = (toks && toks->type == JSON_ARRAY) ? (int)json_len(toks) : 0;
            char **cand0 = NULL;
            if (tn0 > 0) {
                cand0 = malloc((size_t)tn0 * sizeof(char *));
                if (!cand0) break;
                for (int t = 0; t < tn0; t++) {
                    const json_t *tv = json_get(toks, t);
                    const char *ts = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
                    size_t ln = strlen(ts) + 1;
                    cand0[t] = malloc(ln);
                    if (cand0[t]) memcpy(cand0[t], ts, ln);
                }
            }
            int sn;
            char **stripped = verify_strip_command_prefix(cand0, tn0, &sn);
            int nn;
            char **norm = ve_normalize_tokens(stripped, sn, &nn);
            long st = 0;
            int has_status = ve_segment_status_pub(segs, (long)si, exit_code, &st);
            if (has_status || !attributed) {
                for (int ei = 0; ei < eq_count && !result; ei++) {
                    int en;
                    char **cand_eq = ve_normalize_tokens(eqs[ei], eq_lens[ei], &en);
                    int match = (nn >= en);
                    for (int t = 0; match && t < en; t++)
                        if (strcmp(norm[t], cand_eq[t]) != 0) match = 0;
                    if (match) {
                        result = (verify_match_t*)calloc(1, sizeof(verify_match_t));
                        result->canonical = xstrdup(canonical_commands[ci]);
                        int trail = nn - en;
                        result->trailing = malloc((size_t)(trail > 0 ? trail : 1) * sizeof(char *));
                        result->trailing_n = trail;
                        for (int t = 0; t < trail; t++) result->trailing[t] = xstrdup(norm[en + t]);
                        result->status = (int)st;
                        result->has_status = has_status;
                    }
                    for (int t = 0; t < en; t++) free(cand_eq[t]);
                    free(cand_eq);
                }
            }
            for (int t = 0; t < nn; t++) free(norm[t]);
            free(norm);
            if (cand0) {
                for (int t = 0; t < tn0; t++) free(cand0[t]);
                free(cand0);
            }
        }
        for (int ei = 0; ei < eq_count; ei++) free_tokens(eqs[ei], eq_lens[ei]);
        free(eqs); free(eq_lens);
        free_tokens(needle, nl);
    }
    json_free(segs);
    return result;
}

/* PoP: verify_kind_for_command @ agent/verification_evidence.py:_kind_for_command */
verify_kind_t verify_kind_for_command(const char *canonical) {
    char low[1024]; int i = 0;
    for (; canonical && canonical[i] && i < (int)sizeof(low)-1; i++)
        low[i] = (char)tolower((unsigned char)canonical[i]);
    low[i] = '\0';
    if (strstr(low, "lint") || strstr(low, "eslint") || strstr(low, "ruff")) return VERIFY_KIND_LINT;
    if (strstr(low, "typecheck") || strstr(low, "tsc") || strstr(low, "mypy") ||
        strstr(low, "pyright") || strstr(low, "ty")) return VERIFY_KIND_TYPECHECK;
    if (strstr(low, "build")) return VERIFY_KIND_BUILD;
    if (strstr(low, "fmt") || strstr(low, "format")) return VERIFY_KIND_FORMAT;
    if (strstr(low, "check") && !strstr(low, "test")) return VERIFY_KIND_CHECK;
    return VERIFY_KIND_TEST;
}

/* PoP: verify_looks_like_target @ agent/verification_evidence.py:_looks_like_target */
bool verify_looks_like_target(const char *arg) {
    if (!arg || !arg[0] || arg[0] == '-' || strchr(arg, '=')) return false;
    if (strchr(arg, '/') || strchr(arg, 92) || strstr(arg, "::")) return true;
    size_t len = strlen(arg);
    const char *exts[] = {".py",".js",".jsx",".ts",".tsx",".rs",".go",".java"};
    for (int i = 0; i < 8; i++) if (len >= strlen(exts[i]) &&
        strcmp(arg + len - strlen(exts[i]), exts[i]) == 0) return true;
    /* startswith prefixes (not equality): "tests_old" matches "tests". */
    if (strncmp(arg, "test_", 5) == 0 || strncmp(arg, "tests", 5) == 0 ||
        strncmp(arg, "spec", 4) == 0 || strncmp(arg, "__tests__", 9) == 0) return true;
    return false;
}

/* PoP: verify_scope_for_args @ agent/verification_evidence.py:_scope_for_args */
verify_scope_t verify_scope_for_args(char **args, int n) {
    for (int i = 0; i < n; i++) if (verify_looks_like_target(args[i])) return VERIFY_SCOPE_TARGETED;
    return VERIFY_SCOPE_FULL;
}

/* Faithful _is_under (agent/verification_evidence.py): absolute
 * token (after expanduser) equals or lies beneath base, both
 * resolved (symlinks via realpath on the existing prefix,
 * lexical . / .. normalization, ntpath case-insensitive
 * compare). Relative base resolves against cwd like
 * Path.resolve(). */
static int ve_is_sep(char c) { return c == '/' || c == 92; }

static void ve_expanduser(const char *path, char *out, size_t outsz) {
    if (path[0] == '~' && (path[1] == '\0' || ve_is_sep(path[1]))) {
        const char *home = getenv("HOME");
        if (!home || !*home) home = getenv("USERPROFILE");
        if (home && *home) {
            snprintf(out, outsz, "%s%s", home, path + 1);
            return;
        }
    }
    snprintf(out, outsz, "%s", path);
}

static int ve_is_absolute_nt(const char *p) {
    if (ve_is_sep(p[0])) return 1;
    if (((p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z')) &&
        p[1] == ':' && ve_is_sep(p[2])) return 1;
    return 0;
}

/* Resolve: expanduser already applied by caller. Lowercased
 * normalized absolute string. Longest existing prefix goes
 * through realpath(); the remainder is normalized lexically. */
static void ve_resolve_path(const char *path, char *out, size_t outsz) {
    char exp[1024];
    ve_expanduser(path, exp, sizeof(exp));
    char work[1024];
    if (!ve_is_absolute_nt(exp)) {
        char cwd[512];
        if (!getcwd(cwd, sizeof(cwd))) cwd[0] = '\0';
        snprintf(work, sizeof(work), "%s/%s", cwd, exp);
    } else {
        snprintf(work, sizeof(work), "%s", exp);
    }
    for (char *p = work; *p; p++)
        if (*p == 92) *p = '/';
    /* drive prefix */
    char drive[4] = "";
    const char *rest = work;
    if (work[0] && work[1] == ':') {
        drive[0] = work[0]; drive[1] = ':'; drive[2] = '\0';
        rest = work + 2;
    } else if (work[0] == '/') {
        /* ntpath: a root-relative path resolves on the current
         * drive (Path("/").resolve() == cwd drive root). */
        char cwd[512];
        if (getcwd(cwd, sizeof(cwd)) && cwd[0] && cwd[1] == ':') {
            drive[0] = cwd[0]; drive[1] = ':'; drive[2] = '\0';
        }
    }
    /* split components */
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", rest);
    char *comps[128];
    int ncomp = 0;
    char *save = NULL;
    for (char *tok = strtok_r(buf, "/", &save); tok && ncomp < 128;
         tok = strtok_r(NULL, "/", &save))
        comps[ncomp++] = tok;
    /* find longest existing prefix via realpath */
    char prefix[1024];
    int exist_upto = -1;
    char realbuf[1024];
    realbuf[0] = '\0';
    for (int kk = ncomp; kk >= 0; kk--) {
        prefix[0] = '\0';
        if (drive[0]) snprintf(prefix, sizeof(prefix), "%s/", drive);
        else snprintf(prefix, sizeof(prefix), "/");
        for (int j = 0; j < kk; j++) {
            if (j) strncat(prefix, "/", sizeof(prefix) - strlen(prefix) - 1);
            strncat(prefix, comps[j], sizeof(prefix) - strlen(prefix) - 1);
        }
        char *rp = realpath(prefix, NULL);
        if (rp) {
            snprintf(realbuf, sizeof(realbuf), "%s", rp);
            free(rp);
            exist_upto = kk;
            break;
        }
    }
    /* Components from the resolved prefix (lexically normalized
     * already by realpath), then the lexical remainder. */
    char stack[128][256];
    int nstack = 0;
    if (exist_upto >= 0) {
        for (char *p = realbuf; *p; p++)
            if (*p == 92) *p = '/';
        const char *r = realbuf;
        if (r[0] && r[1] == ':') r += 2;
        char rbuf[1024];
        snprintf(rbuf, sizeof(rbuf), "%s", r);
        char *sv = NULL;
        for (char *tok = strtok_r(rbuf, "/", &sv); tok && nstack < 128;
             tok = strtok_r(NULL, "/", &sv)) {
            snprintf(stack[nstack++], sizeof(stack[0]), "%s", tok);
        }
        for (int j = exist_upto; j < ncomp; j++) {
            if (strcmp(comps[j], ".") == 0) continue;
            if (strcmp(comps[j], "..") == 0) {
                if (nstack > 0) nstack--;
                continue;
            }
            if (nstack < 128) snprintf(stack[nstack++], sizeof(stack[0]), "%s", comps[j]);
        }
    } else {
        for (int j = 0; j < ncomp; j++) {
            if (strcmp(comps[j], ".") == 0) continue;
            if (strcmp(comps[j], "..") == 0) {
                if (nstack > 0) nstack--;
                continue;
            }
            if (nstack < 128) snprintf(stack[nstack++], sizeof(stack[0]), "%s", comps[j]);
        }
    }
    out[0] = '\0';
    if (drive[0]) snprintf(out, outsz, "%s/", drive);
    else snprintf(out, outsz, "/");
    for (int j = 0; j < nstack; j++) {
        if (j) strncat(out, "/", outsz - strlen(out) - 1);
        strncat(out, stack[j], outsz - strlen(out) - 1);
    }
    for (char *p = out; *p; p++)
        if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');
}

bool verify_is_under(const char *token, const char *base) {
    if (!token || !base || !base[0]) return false;
    char exp[1024];
    ve_expanduser(token, exp, sizeof(exp));
    if (!ve_is_absolute_nt(exp)) return false;
    char rt[1024], rb[1024];
    ve_resolve_path(token, rt, sizeof(rt));
    ve_resolve_path(base, rb, sizeof(rb));
    if (strcmp(rt, rb) == 0) return true;
    size_t bl = strlen(rb);
    return strncmp(rt, rb, bl) == 0 && (rb[bl - 1] == '/' || rt[bl] == '/');
}

static const char *ve_tempdir(void) {
    const char *t = getenv("TMPDIR");
    if (t && *t) return t;
    t = getenv("TEMP");
    if (t && *t) return t;
    t = getenv("TMP");
    if (t && *t) return t;
    return "/tmp";
}

/* PoP: verify_is_under_temp_dir (legacy split name; Python unified into _is_under) */
bool verify_is_under_temp_dir(const char *token) {
    return verify_is_under(token, ve_tempdir());
}
/* PoP: verify_is_under_root @ agent/verification_evidence.py:_is_under (root arm) */

bool verify_is_under_root(const char *token, const char *root) {
    return verify_is_under(token, root);
}

/* PoP: verify_is_temp_script_path @ agent/verification_evidence.py:_is_temp_script_path */
bool verify_is_temp_script_path(const char *token, const char *root) {
    if (!token || !token[0]) return false;
    char exp[1024];
    ve_expanduser(token, exp, sizeof(exp));
    const char *name = exp;
    for (const char *p = exp; *p; p++)
        if (ve_is_sep(*p)) name = p + 1;
    bool prefixed = false;
    for (int i = 0; i < VERIFY_AD_HOC_PREFIX_COUNT; i++)
        if (strncmp(name, VERIFY_AD_HOC_PREFIXES[i], strlen(VERIFY_AD_HOC_PREFIXES[i])) == 0) { prefixed = true; break; }
    if (!prefixed) return false;
    return verify_is_under(token, ve_tempdir()) && !verify_is_under(token, root);
}

/* PoP: _is_interpreter_token @ agent/verification_evidence.py */
static int ve_is_interpreter_token(const char *token) {
    const char *name = token;
    for (const char *p = token; *p; p++)
        if (*p == '/' || *p == 92) name = p + 1;
    char buf[256];
    snprintf(buf, sizeof(buf), "%s", name);
    size_t bl = strlen(buf);
    static const char *sufs[] = {".exe", ".bat", ".cmd"};
    for (int i = 0; i < 3; i++) {
        size_t sl = strlen(sufs[i]);
        if (bl >= sl) {
            int eq = 1;
            for (size_t k = 0; k < sl; k++) {
                char a = buf[bl - sl + k];
                if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
                if (a != sufs[i][k]) eq = 0;
            }
            if (eq) { buf[bl - sl] = '\0'; bl -= sl; break; }
        }
    }
    static const char *names[] = {"python3", "python", "node", "bash", "ruby", "perl", "py", "sh"};
    for (int i = 0; i < 8; i++) {
        size_t nl = strlen(names[i]);
        if (strncmp(buf, names[i], nl) != 0) continue;
        const char *rest = buf + nl;
        if (!*rest) return 1;
        /* (?:[0-9]+(?:\.[0-9]+)*)?$ */
        const char *p = rest;
        int ok = 1;
        int any = 0;
        while (*p >= '0' && *p <= '9') { p++; any = 1; }
        if (!any) continue;
        while (*p == '.') {
            p++;
            int d2 = 0;
            while (*p >= '0' && *p <= '9') { p++; d2++; }
            if (!d2) { ok = 0; break; }
        }
        if (ok && *p == '\0') return 1;
    }
    return 0;
}

/* PoP: verify_ad_hoc_script_args @ agent/verification_evidence.py:_ad_hoc_script_args */
char **verify_ad_hoc_script_args(char **tokens, int n, const char *root, int *out_n) {
    char **cand = verify_strip_command_prefix(tokens, n, &n);
    *out_n = 0;
    if (n == 0) return NULL;
    if (verify_is_temp_script_path(cand[0], root)) {
        *out_n = n - 1;
        char **trail = (char**)malloc((n>1?n-1:1)*sizeof(char*));
        for (int i = 1; i < n; i++) trail[i-1] = xstrdup(cand[i]);
        return trail;
    }
    /* Path(command).name == "env" and next is an interpreter. */
    {
        const char *name = cand[0];
        for (const char *p = cand[0]; *p; p++)
            if (*p == '/' || *p == 92) name = p + 1;
        if (strcmp(name, "env") == 0 && n > 1 && ve_is_interpreter_token(cand[1])) {
            cand += 1;
            n -= 1;
        }
    }
    if (ve_is_interpreter_token(cand[0])) {
        for (int idx = 1; idx < n; idx++) {
            if (verify_is_temp_script_path(cand[idx], root)) {
                *out_n = n - idx - 1;
                char **trail = (char**)malloc((n-idx-1>0?n-idx-1:1)*sizeof(char*));
                for (int i = idx+1; i < n; i++) trail[i-idx-1] = xstrdup(cand[i]);
                return trail;
            }
            if (strcmp(cand[idx], "--") != 0 && cand[idx][0] != '-') return NULL;
        }
    }
    *out_n = 0;
    return NULL;
}

/* PoP: verify_find_ad_hoc_match @ agent/verification_evidence.py:_find_ad_hoc_match
 * posix=True segmentation first, posix=False retry (Windows
 * backslash paths), segment status must be provable. */
extern json_t *ve_split_shell_segments(const char *command, bool posix);
extern bool ve_segment_status_pub(const json_t *segments, long match_index, long exit_code, long *out);

char **verify_find_ad_hoc_match(const char *command, const char *root, int exit_code, int *out_n) {
    *out_n = 0;
    if (!command) return NULL;
    for (int pi = 0; pi < 2; pi++) {
        bool posix = (pi == 0);
        json_t *segs = ve_split_shell_segments(command, posix);
        if (!segs || segs->type != JSON_ARRAY) { json_free(segs); continue; }
        size_t nseg = json_len(segs);
        for (size_t si = 0; si < nseg; si++) {
            const json_t *seg = json_get(segs, si);
            const json_t *toks = seg ? json_obj_get(seg, "tokens") : NULL;
            int n = (toks && toks->type == JSON_ARRAY) ? (int)json_len(toks) : 0;
            char **tokens = NULL;
            if (n > 0) {
                tokens = malloc((size_t)n * sizeof(char *));
                if (!tokens) continue;
                for (int t = 0; t < n; t++) {
                    const json_t *tv = json_get(toks, t);
                    const char *ts = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
                    size_t ln = strlen(ts) + 1;
                    tokens[t] = malloc(ln);
                    if (tokens[t]) memcpy(tokens[t], ts, ln);
                }
            }
            int tn = 0;
            char **trail = verify_ad_hoc_script_args(tokens, n, root, &tn);
            if (tokens) {
                for (int t = 0; t < n; t++) free(tokens[t]);
                free(tokens);
            }
            if (trail) {
                long st;
                if (ve_segment_status_pub(segs, (long)si, exit_code, &st)) {
                    *out_n = tn;
                    json_free(segs);
                    return trail;
                }
                for (int t = 0; t < tn; t++) free(trail[t]);
                free(trail);
            }
        }
        json_free(segs);
    }
    *out_n = 0;
    return NULL;
}

/* PoP: verify_summarize_output @ agent/verification_evidence.py:_summarize_output */
char *verify_summarize_output(const char *output) {
    const char *text = output ? output : "";
    /* Python: (output or "").strip() -- both ends, all whitespace. */
    while (*text == ' ' || *text == 9 || *text == 10 || *text == 13 ||
           *text == 11 || *text == 12) text++;
    size_t len = strlen(text);
    while (len > 0 && (text[len-1] == ' ' || text[len-1] == 9 || text[len-1] == 10 ||
                       text[len-1] == 13 || text[len-1] == 11 || text[len-1] == 12)) len--;
    if (len <= VERIFY_MAX_OUTPUT_SUMMARY_CHARS) {
        char *r = (char*)malloc(len+1);
        memcpy(r, text, len); r[len]='\0';
        return r;
    }
    int head = VERIFY_MAX_OUTPUT_SUMMARY_CHARS / 3;
    int tail = VERIFY_MAX_OUTPUT_SUMMARY_CHARS - head;
    int omitted = (int)len - VERIFY_MAX_OUTPUT_SUMMARY_CHARS;
    size_t need = (size_t)head + tail + 64;
    char *r = (char*)malloc(need);
    char *p = r;
    memcpy(p, text, head); p += head;
    int n = snprintf(p, need-(p-r), "\n... [%d chars omitted] ...\n", omitted);
    p += n;
    memcpy(p, text + len - tail, tail); p += tail;
    *p = '\0';
    return r;
}

void verification_classify(const char *command, const char *cwd,
                           const char *session_id, int exit_code,
                           const char *output, char **verify_commands, int nvc,
                           const char *root, verification_evidence_t *out) {
    memset(out, 0, sizeof(*out));
    out->valid = false;
    if (!command || !command[0]) return;

    char *canonical = NULL;
    char **trailing = NULL; int trailing_n = 0;
    bool is_ad_hoc = false;
    int match_status = exit_code;

    verify_match_t *m = verify_find_canonical_match(command, verify_commands, nvc, exit_code, 1);
    if (!m && nvc == 0) {
        int an;
        char **am = verify_find_ad_hoc_match(command, root, exit_code, &an);
        if (am) {
            canonical = xstrdup("ad-hoc verification script");
            trailing = am; trailing_n = an;
            is_ad_hoc = true;
        }
    } else if (m) {
        canonical = m->canonical;
        trailing = m->trailing; trailing_n = m->trailing_n;
        if (m->has_status) match_status = m->status;
        free(m);
    }
    if (!canonical) return;

    out->valid = true;
    snprintf(out->command, sizeof(out->command), "%s", command);
    snprintf(out->canonical_command, sizeof(out->canonical_command), "%s", canonical);
    out->kind = is_ad_hoc ? VERIFY_KIND_AD_HOC : verify_kind_for_command(canonical);
    out->scope = is_ad_hoc ? VERIFY_SCOPE_TARGETED : verify_scope_for_args(trailing, trailing_n);
    out->status = (match_status == 0) ? VERIFY_STATUS_PASSED : VERIFY_STATUS_FAILED;
    out->exit_code = exit_code;
    snprintf(out->cwd, sizeof(out->cwd), "%s", cwd ? cwd : ".");
    snprintf(out->root, sizeof(out->root), "%s", root ? root : (cwd ? cwd : "."));
    snprintf(out->session_id, sizeof(out->session_id), "%s", session_id ? session_id : "default");
    char *sum = verify_summarize_output(output);
    snprintf(out->output_summary, sizeof(out->output_summary), "%s", sum ? sum : "");
    free(sum);
    free(canonical);
    free_tokens(trailing, trailing_n);
}

/* ── persistence (libdb JSON ledger) ────────────────────────────── */

#include "db.h"

/* Python's _utc_now() is datetime.now(UTC).isoformat(): ISO-8601 WITH
 * microseconds and a +00:00 offset, e.g. "2026-12-02T06:40:05.123456+00:00".
 * The port emitted second granularity, so "did this edit come after that
 * event?" -- the whole staleness rule -- could not be answered for anything
 * that happened inside one second. */
static void ve_utc_now(char *out, size_t outsz) {
    if (!out || outsz == 0) return;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tm;
    gmtime_r(&ts.tv_sec, &tm);
    char base[32];
    strftime(base, sizeof base, "%Y-%m-%dT%H:%M:%S", &tm);
    long usec = (long)(ts.tv_nsec / 1000);
    if (usec)
        snprintf(out, outsz, "%s.%06ld+00:00", base, usec);
    else
        snprintf(out, outsz, "%s+00:00", base);
}

/* Exported accessor for the watercup gate (mirrors Python _utc_now). */
void verify_utc_now(char *out, size_t outsz) { ve_utc_now(out, outsz); }

/* Mirrors Python _db_path(): get_hermes_home() / "verification_evidence.db".
 * Caller frees. */
char *verify_db_path(void) {
    char home[1024];
    hermes_home_dir(home, sizeof(home));
    size_t hl = strlen(home);
    while (hl > 1 && (home[hl - 1] == '/' || home[hl - 1] == '\\')) home[--hl] = '\0';
    const char *name = "verification_evidence.db";
    char *out = (char *)malloc(hl + 1 + strlen(name) + 1);
    if (!out) return NULL;
    sprintf(out, "%s/%s", home, name);
    return out;
}


/* json_escape_string provided by libjson (hermes_json.h) — shared by all ports. */

static const char *kind_str(verify_kind_t k) {
    switch (k) {
        case VERIFY_KIND_LINT: return "lint";
        case VERIFY_KIND_TYPECHECK: return "typecheck";
        case VERIFY_KIND_BUILD: return "build";
        case VERIFY_KIND_FORMAT: return "format";
        case VERIFY_KIND_CHECK: return "check";
        case VERIFY_KIND_AD_HOC: return "ad_hoc";
        case VERIFY_KIND_VERIFY: return "verify";
        default: return "test";
    }
}
static const char *scope_str(verify_scope_t s) { return s==VERIFY_SCOPE_TARGETED ? "targeted" : "full"; }
static const char *status_str(verify_status_t s) { return s==VERIFY_STATUS_PASSED ? "passed" : "failed"; }

static char *db_key(const char *session_id, const char *root) {
    char *k = (char*)malloc(strlen(session_id)+strlen(root)+32);
    sprintf(k, "verify:%s:%s", session_id, root);
    return k;
}

/* Shared insert path (mirrors _insert_evidence): append the
 * event to the (session,root) array and clear the edited
 * record. Caller fills `out` (valid evidence). */
static bool ve_insert_evidence(const char *db_dir, verification_evidence_t *out) {
    char *err = NULL;
    db_t *db = db_open(db_dir, &err);
    if (!db) { free(err); return false; }

    char now[64]; ve_utc_now(now, sizeof now);

    char *k = db_key(out->session_id, out->root);
    char *existing = db_load(db, k, &err);
    free(err); err = NULL;

    /* events array */
    char *events_json;
    if (existing && existing[0]=='[') events_json = xstrdup(existing);
    else events_json = xstrdup("[]");
    free(existing);

    char *esc_cmd = json_escape_string(out->command);
    char *esc_can = json_escape_string(out->canonical_command);
    char *esc_cwd = json_escape_string(out->cwd);
    char *esc_root = json_escape_string(out->root);
    char *esc_sid = json_escape_string(out->session_id);
    char *esc_out = json_escape_string(out->output_summary);

    /* Build "[<existing objects>,<new object>]" explicitly. The printf form mixed
     * a precision-truncated copy of the previous array with a separator chosen
     * by looking at events_json[1], and the empty case ("[]") came out as "[[,":
     * a file no reader can parse. Object framing is now literal. */
    size_t cap = strlen(events_json) + 4096;
    char *new_events = (char*)malloc(cap);
    size_t w = 0;
    new_events[w++] = '[';
    if (strlen(events_json) > 2) {                  /* "[{..},{..}]" -> "{..},{..}" */
        size_t inner = strlen(events_json) - 2;
        memcpy(new_events + w, events_json + 1, inner);
        w += inner;
        new_events[w++] = ',';
    }
    w += (size_t)snprintf(new_events + w, cap - w,
        "{\"created_at\":%s,\"command\":%s,\"canonical_command\":%s,"
        "\"kind\":%s,\"scope\":%s,\"status\":%s,\"exit_code\":%d,\"cwd\":%s,"
        "\"root\":%s,\"session_id\":%s,\"output_summary\":%s}",
        json_escape_string(now), esc_cmd, esc_can,
        json_escape_string(kind_str(out->kind)), json_escape_string(scope_str(out->scope)),
        json_escape_string(status_str(out->status)), out->exit_code, esc_cwd,
        esc_root, esc_sid, esc_out);
    new_events[w++] = ']';
    new_events[w] = '\0';
    if (getenv("VERIF_DUMP")) fprintf(stderr, "[save] key=%s evj_len=%zu evj_first=%c%c new=%s\n", k, strlen(events_json), events_json[0], events_json[1]?events_json[1]:'?', new_events);
    bool ok = db_save(db, k, new_events);
    free(new_events);
    free(k);
    if (ok) {
        /* Mirror _insert_evidence's state upsert: recording evidence
         * clears the edit stamp and the changed-paths set for this
         * session/root (last_edit_at = NULL, changed_paths = []). */
        char *ek = (char*)malloc(strlen(out->root) + strlen(out->session_id) + 32);
        sprintf(ek, "verify:%s:%s:edited", out->session_id, out->root);
        db_save(db, ek, "{\"edited_at\":null,\"changed_paths\":[]}");
        free(ek);
    }
    db_close(db);
    return ok;
}

bool verification_record_result(const char *db_dir, const char *command,
                                const char *cwd, const char *session_id,
                                int exit_code, const char *output,
                                char **verify_commands, int nvc, const char *root,
                                verification_evidence_t *out) {
    verification_classify(command, cwd, session_id, exit_code, output,
                           verify_commands, nvc, root, out);
    if (!out->valid) return false;
    return ve_insert_evidence(db_dir, out);
}

/* Mirror record_verify_run: construct the fixed "hermes verify"
 * evidence directly (canonical is hardcoded regardless of the
 * command argument) and insert it. `root` is the caller's
 * resolved root (facts root applied by the caller). */
bool verification_record_verify_run(const char *db_dir, const char *root,
                                    const char *session_id, bool ok,
                                    const char *command, const char *scope,
                                    const char *output,
                                    verification_evidence_t *out) {
    memset(out, 0, sizeof(*out));
    out->valid = true;
    snprintf(out->command, sizeof(out->command), "%s", command ? command : "hermes verify");
    snprintf(out->canonical_command, sizeof(out->canonical_command), "%s", "hermes verify");
    out->kind = VERIFY_KIND_VERIFY;
    out->scope = (scope && strcmp(scope, "targeted") == 0) ? VERIFY_SCOPE_TARGETED : VERIFY_SCOPE_FULL;
    out->status = ok ? VERIFY_STATUS_PASSED : VERIFY_STATUS_FAILED;
    out->exit_code = ok ? 0 : 1;
    snprintf(out->cwd, sizeof(out->cwd), "%s", root ? root : ".");
    snprintf(out->root, sizeof(out->root), "%s", root ? root : ".");
    snprintf(out->session_id, sizeof(out->session_id), "%s",
             (session_id && session_id[0]) ? session_id : "default");
    char *sum = verify_summarize_output(output ? output : "");
    snprintf(out->output_summary, sizeof(out->output_summary), "%s", sum ? sum : "");
    free(sum);
    return ve_insert_evidence(db_dir, out);
}

/* Exported insert (mirrors _insert_evidence) for an already
 * classified evidence struct. */
bool verify_insert_evidence(const char *db_dir, verification_evidence_t *ev) {
    return ve_insert_evidence(db_dir, ev);
}

/* Parse an events array record; caller owns. NULL when absent/invalid. */
static bool ve_json_str_field(const char *json, const char *key, char *out, size_t outsz);
static json_t *ve_load_array(db_t *db, const char *key) {
    char *err = NULL;
    char *raw = db_load(db, key, &err);
    free(err);
    if (!raw) return NULL;
    json_t *j = json_parse(raw, &err);
    free(err);
    free(raw);
    if (j && j->type != JSON_ARRAY) { json_free(j); return NULL; }
    return j;
}

static bool ve_save_array(db_t *db, const char *key, json_t *arr) {
    char *s = json_serialize(arr);
    bool ok = s && db_save(db, key, s);
    free(s);
    return ok;
}

static const char *ve_event_created(const json_t *ev) {
    const json_t *v = ev ? json_obj_get(ev, "created_at") : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}

/* Mirror _prune_old_events over the libdb layout: per-key cap,
 * state expiry, age expiry, global cap -- never dropping an
 * event still referenced by a state (edited) record. Referenced
 * event for a key = its newest array element while an edited
 * record exists. */
bool verify_prune_old_events(const char *db_dir, const char *session_id, const char *root) {
    char *err = NULL;
    db_t *db = db_open(db_dir, &err);
    if (!db) { free(err); return false; }

    char cutoff[64];
    {
        time_t now_t = time(NULL) - (time_t)VERIFY_MAX_EVIDENCE_AGE_DAYS * 86400;
        struct tm tmv;
        gmtime_r(&now_t, &tmv);
        char base[32];
        strftime(base, sizeof(base), "%Y-%m-%dT%H:%M:%S", &tmv);
        snprintf(cutoff, sizeof(cutoff), "%s.000000+00:00", base);
    }

    /* Enumerate verify ledger files directly: libdb sanitizes
     * ':' to '_' in file names (make_path), so db_list returns
     * mangled keys ("verify_s_r") that no longer carry the
     * logical prefix. File basenames round-trip through
     * db_load/db_save/db_delete unchanged, so use them as keys. */
    size_t nkeys = 0;
    char **keys = NULL;
    {
        DIR *dir = opendir(db_dir);
        if (dir) {
            size_t capk = 64;
            keys = (char**)calloc(capk, sizeof(char*));
            struct dirent *ent;
            while ((ent = readdir(dir)) != NULL) {
                const char *name = ent->d_name;
                size_t nl = strlen(name);
                if (nl < 12) continue;
                if (strcmp(name + nl - 5, ".json") != 0) continue;
                if (nl > 10 && strcmp(name + nl - 10, ".meta.json") == 0) continue;
                if (strncmp(name, "verify_", 7) != 0) continue;
                if (nkeys == capk) {
                    capk *= 2;
                    keys = (char**)realloc(keys, capk * sizeof(char*));
                }
                keys[nkeys] = strndup(name, nl - 5);
                nkeys++;
            }
            closedir(dir);
        }
    }

    /* Rule 1: per-(session,root) cap, keep newest. */
    {
        char *k = db_key(session_id, root);
        json_t *arr = ve_load_array(db, k);
        if (arr) {
            bool changed = false;
            while (arr->c.count > VERIFY_MAX_EVENTS_PER_SESSION_ROOT) {
                json_array_remove(arr, 0);
                changed = true;
            }
            if (changed) ve_save_array(db, k, arr);
            json_free(arr);
        }
        free(k);
    }

    /* Rule 2: expire state (edited) records, globally. */
    for (size_t ki = 0; ki < nkeys; ki++) {
        const char *key = keys[ki];
        size_t kl = strlen(key);
        if (kl < 14 || strcmp(key + kl - 7, "_edited") != 0) continue;
        if (strncmp(key, "verify_", 7) != 0) continue;
        char *raw = db_load(db, key, &err);
        free(err); err = NULL;
        if (!raw) continue;
        json_t *rec = json_parse(raw, &err);
        free(err); err = NULL;
        char edit_ts[64] = "";
        if (rec) ve_json_str_field(rec && rec->type == JSON_OBJECT ? raw : raw, "edited_at", edit_ts, sizeof(edit_ts));
        bool del = (edit_ts[0] && strcmp(edit_ts, cutoff) < 0);
        if (!del && !edit_ts[0]) {
            char *base = (char*)malloc(kl - 7 + 1);
            memcpy(base, key, kl - 7);
            base[kl - 7] = '\0';
            json_t *arr = ve_load_array(db, base);
            if (arr && arr->c.count > 0) {
                const char *ca = ve_event_created(arr->c.items[arr->c.count - 1]);
                if (ca[0] && strcmp(ca, cutoff) < 0) del = true;
            }
            if (arr) json_free(arr);
            free(base);
        }
        if (rec) json_free(rec);
        free(raw);
        if (del) db_delete(db, key);
    }

    /* Rule 3: age expiry, globally, protecting referenced events. */
    for (size_t ki = 0; ki < nkeys; ki++) {
        const char *key = keys[ki];
        if (strncmp(key, "verify_", 7) != 0) continue;
        size_t kl = strlen(key);
        if (kl >= 7 && strcmp(key + kl - 7, "_edited") == 0) continue;
        char *ek = (char*)malloc(kl + 9);
        sprintf(ek, "%s:edited", key);
        bool referenced = db_exists(db, ek);
        free(ek);
        json_t *arr = ve_load_array(db, key);
        if (!arr) continue;
        size_t orig_last = arr->c.count ? arr->c.count - 1 : 0;
        bool changed = false;
        for (size_t idx = arr->c.count; idx-- > 0;) {
            const char *ca = ve_event_created(arr->c.items[idx]);
            if (strcmp(ca, cutoff) < 0 && !(referenced && idx == orig_last)) {
                json_array_remove(arr, idx);
                changed = true;
            }
        }
        if (changed) ve_save_array(db, key, arr);
        json_free(arr);
    }

    /* Rule 4: global cap over unreferenced events. */
    {
        typedef struct { char *created; char *key; size_t idx; bool referenced; } ve_ent_t;
        ve_ent_t *ents = NULL;
        size_t nent = 0, capent = 0;
        for (size_t ki = 0; ki < nkeys; ki++) {
            const char *key = keys[ki];
            if (strncmp(key, "verify_", 7) != 0) continue;
            size_t kl = strlen(key);
            if (kl >= 7 && strcmp(key + kl - 7, "_edited") == 0) continue;
            char *ek = (char*)malloc(kl + 9);
            sprintf(ek, "%s:edited", key);
            bool referenced = db_exists(db, ek);
            free(ek);
            json_t *arr = ve_load_array(db, key);
            if (!arr) continue;
            for (size_t idx = 0; idx < arr->c.count; idx++) {
                if (nent == capent) {
                    capent = capent ? capent * 2 : 64;
                    ents = (ve_ent_t*)realloc(ents, capent * sizeof(ve_ent_t));
                }
                ents[nent].created = xstrdup(ve_event_created(arr->c.items[idx]));
                ents[nent].key = xstrdup(key);
                ents[nent].idx = idx;
                ents[nent].referenced = referenced && (idx == arr->c.count - 1);
                nent++;
            }
            json_free(arr);
        }
        if (nent > VERIFY_MAX_TOTAL_UNREFERENCED_EVENTS) {
            /* sort indices newest-first by created_at (insertion sort
             * over pointers into ents; bounded work for gate-scale data,
             * and the cap only triggers on very large ledgers) */
            size_t *order = (size_t*)malloc(nent * sizeof(size_t));
            for (size_t i = 0; i < nent; i++) order[i] = i;
            for (size_t a = 1; a < nent; a++) {
                size_t v = order[a];
                size_t b = a;
                while (b > 0 && strcmp(ents[order[b - 1]].created, ents[v].created) < 0) {
                    order[b] = order[b - 1];
                    b--;
                }
                order[b] = v;
            }
            bool *keep = (bool*)calloc(nent, sizeof(bool));
            for (size_t i = 0; i < nent && i < VERIFY_MAX_TOTAL_UNREFERENCED_EVENTS; i++)
                keep[order[i]] = true;
            /* delete unreferenced + unkept, per key from the back */
            for (size_t ki = 0; ki < nkeys; ki++) {
                const char *key = keys[ki];
                json_t *arr = ve_load_array(db, key);
                if (!arr) continue;
                bool changed = false;
                for (size_t idx = arr->c.count; idx-- > 0;) {
                    for (size_t e = 0; e < nent; e++) {
                        if (strcmp(ents[e].key, key) == 0 && ents[e].idx == idx &&
                            !ents[e].referenced && !keep[e]) {
                            json_array_remove(arr, idx);
                            changed = true;
                            break;
                        }
                    }
                }
                if (changed) ve_save_array(db, key, arr);
                json_free(arr);
            }
            free(keep);
            free(order);
        }
        for (size_t e = 0; e < nent; e++) { free(ents[e].created); free(ents[e].key); }
        free(ents);
    }

    for (size_t ki = 0; ki < nkeys; ki++) free(keys[ki]);
    free(keys);
    db_close(db);
    return true;
}

bool verification_mark_edited(const char *db_dir, const char *session_id,
                              const char *cwd, const char **paths, int npaths,
                              const char *root) {
    char *err = NULL;
    db_t *db = db_open(db_dir, &err);
    if (!db) { free(err); return false; }
    const char *sid = session_id ? session_id : "default";
    const char *r = root ? root : (cwd ? cwd : ".");
    char *k = db_key(sid, r);
    char *ek = (char*)malloc(strlen(k)+16);
    sprintf(ek, "%s:edited", k);

    char now[64]; ve_utc_now(now, sizeof now);

    /* Mirror mark_workspace_edited: merge with the previously
     * recorded paths, drop empties, dedupe, sort, keep last 200. */
    const char *merged[4096];
    int nmerged = 0;
    char *existing = NULL;
    json_t *ej = NULL;
    {
        existing = db_load(db, ek, &err);
        free(err); err = NULL;
        if (existing) {
            ej = json_parse(existing, &err);
            free(err); err = NULL;
            if (ej) {
                const json_t *cp = json_obj_get(ej, "changed_paths");
                if (cp && cp->type == JSON_ARRAY) {
                    for (size_t k = 0; k < cp->c.count && nmerged < 4096; k++) {
                        const json_t *e = cp->c.items[k];
                        if (e && e->type == JSON_STRING && e->str_val && e->str_val[0])
                            merged[nmerged++] = e->str_val;
                    }
                }
            }
        }
    }
    for (int i = 0; i < npaths && nmerged < 4096; i++) {
        if (paths[i] && paths[i][0]) merged[nmerged++] = paths[i];
    }
    /* sort + dedupe (insertion sort; bounded inputs) */
    for (int a = 1; a < nmerged; a++) {
        const char *v = merged[a];
        int b = a - 1;
        while (b >= 0 && strcmp(merged[b], v) > 0) { merged[b + 1] = merged[b]; b--; }
        merged[b + 1] = v;
    }
    int w = 0;
    for (int a = 0; a < nmerged; a++) {
        if (w == 0 || strcmp(merged[a], merged[w - 1]) != 0) merged[w++] = merged[a];
    }
    if (w > 200) {
        memmove(merged, merged + (w - 200), 200 * sizeof(char *));
        w = 200;
    }
    nmerged = w;

    char *paths_json;
    {
        size_t cap = 8; for (int i = 0; i < nmerged; i++) cap += strlen(merged[i]) + 8;
        paths_json = (char*)malloc(cap);
        int o = sprintf(paths_json, "[");
        for (int i = 0; i < nmerged; i++){ char *e=json_escape_string(merged[i]); o+=sprintf(paths_json+o, "%s%s", i?",":"", e); free(e);}
        o+=sprintf(paths_json+o, "]");
    }
    if (ej) json_free(ej);
    free(existing);

    size_t mcap = strlen(paths_json)+128;
    char *rec = (char*)malloc(mcap);
    snprintf(rec, mcap, "{\"edited_at\":%s,\"changed_paths\":%s}", json_escape_string(now), paths_json);

    bool ok = db_save(db, ek, rec);
    free(rec); free(paths_json); free(ek); free(k);
    db_close(db);
    return ok;
}

/* Read a JSON string field ("key": "value") into out. Returns false when the
 * key is absent or not a string. Small and local on purpose: this file already
 * scans JSON text by hand rather than parsing it. */
static bool ve_json_str_field(const char *json, const char *key, char *out, size_t outsz) {
    if (!json || !key || !out || outsz == 0) return false;
    out[0] = '\0';
    char pat[96];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *k = strstr(json, pat);
    if (!k) return false;
    const char *q = strchr(k + strlen(pat), ':');
    if (!q) return false;
    q++;
    while (*q == ' ' || *q == '\t') q++;
    if (*q != '"') return false;
    q++;
    size_t w = 0;
    while (*q && *q != '"' && w + 1 < outsz) {
        if (*q == '\\' && q[1]) q++;
        out[w++] = *q++;
    }
    out[w] = '\0';
    return true;
}

char *verification_status_json(const char *db_dir, const char *session_id,
                               const char *cwd, char **verify_commands, int nvc,
                               const char *root) {
    char *err = NULL;
    db_t *db = db_open(db_dir, &err);
    if (!db) { free(err); return xstrdup("{\"status\":\"not_applicable\",\"evidence\":null}"); }
    const char *sid = session_id ? session_id : "default";
    const char *r = root ? root : (cwd ? cwd : ".");
    char *k = db_key(sid, r);

    char *events = db_load(db, k, &err);
    free(err); err = NULL;
    char *edited = NULL;
    {
        char *ek = (char*)malloc(strlen(k)+16);
        sprintf(ek, "%s:edited", k);
        edited = db_load(db, ek, &err);
        free(err); err = NULL; free(ek);
    }

    /* changed_paths from the edited record (Python surfaces the
     * merged set; the port hardcoded []). Extract the raw array
     * text with a quote-aware bracket scan. */
    char *changed_json = NULL;
    if (edited && edited[0]=='{') {
        const char *cp = strstr(edited, "\"changed_paths\"");
        if (cp) {
            const char *q = strchr(cp, ':');
            if (q) {
                q++;
                while (*q == ' ' || *q == '\t') q++;
                if (*q == '[') {
                    const char *p = q;
                    int depth = 0;
                    int in_str = 0;
                    while (*p) {
                        char c = *p;
                        if (in_str) {
                            if (c == '\\' && p[1]) p++;
                            else if (c == '"') in_str = 0;
                        } else if (c == '"') in_str = 1;
                        else if (c == '[') depth++;
                        else if (c == ']') { depth--; if (depth == 0) { p++; break; } }
                        p++;
                    }
                    changed_json = (char*)malloc((size_t)(p - q) + 1);
                    memcpy(changed_json, q, (size_t)(p - q));
                    changed_json[p - q] = '\0';
                }
            }
        }
    }
    if (!changed_json) changed_json = xstrdup("[]");

    char *result;
    if (!events || events[0] != '[' || strlen(events) < 3) {
        char *e2 = json_escape_string(r);
        char *s2 = json_escape_string(sid);
        size_t cap = strlen(e2)+strlen(s2)+strlen(changed_json)+96;
        result = (char*)malloc(cap);
        sprintf(result,
            "{\"status\":\"unverified\",\"evidence\":null,\"root\":%s,\"session_id\":%s,\"changed_paths\":%s}",
            e2, s2, changed_json);
        free(e2); free(s2);
    } else {
        /* last event = the LAST object in the array. The previous walk
         * (strrchr '}' then a depth loop) produced a mangled slice that began
         * mid-key, so the evidence the caller received was not valid JSON and
         * the status scan could not find the event's own "status". */
        const char *last_start = NULL;
        for (const char *q = events; (q = strstr(q, "{\"created_at\"")) != NULL; q++)
            last_start = q;
        if (!last_start) last_start = events + (events[0] == '[' ? 1 : 0);
        char *ev_copy = xstrdup(last_start);
        {   /* trim the array's closing bracket and anything after it */
            char *close = strrchr(ev_copy, ']');
            if (close) *close = '\0';
        }

        /* decide stale vs status */
        const char *status = "unverified";
        bool is_stale = false;
        if (edited && edited[0]=='{') {
            /* Python: stale = bool(event and last_edit_at and last_edit_at >
             * event["created_at"]). The port marked stale whenever BOTH keys
             * were PRESENT and never compared them, so once a session had any
             * recorded edit every later verification read as "stale" -- a
             * passing run could never clear it, and the guard reported work as
             * unverified forever. */
            char edit_ts[64] = "", ev_ts[64] = "";
            if (!ve_json_str_field(edited, "edited_at", edit_ts, sizeof edit_ts)) edit_ts[0] = 0;
            if (!ve_json_str_field(ev_copy, "created_at", ev_ts, sizeof ev_ts)) ev_ts[0] = 0;
            /* ISO-8601 timestamps compare correctly as strings. */
            is_stale = (edit_ts[0] && ev_ts[0] && strcmp(edit_ts, ev_ts) > 0);
        }
        if (is_stale) {
            status = "stale";
        } else {
            /* pull status from event */
            char *st = strstr(ev_copy, "\"status\"");
            if (st) {
                char *q = strchr(st, ':'); if (q) { q++; while (*q==' '||*q=='"') q++;
                    if (strncmp(q, "passed", 6)==0) status="passed";
                    else if (strncmp(q,"failed",6)==0) status="failed"; }
            }
        }
        char *e2 = json_escape_string(r);
        char *s2 = json_escape_string(sid);
        size_t cap = strlen(status)+strlen(ev_copy)+strlen(e2)+strlen(s2)+strlen(changed_json)+192;
        result = (char*)malloc(cap);
        char *st_esc = json_escape_string(status);
        sprintf(result,
            "{\"status\":%s,\"evidence\":%s,\"root\":%s,\"session_id\":%s,\"changed_paths\":%s}",
            st_esc, ev_copy, e2, s2, changed_json);
        free(st_esc);
        free(e2); free(s2); free(ev_copy);
    }
    free(k);
    if (events) free(events);
    if (edited) free(edited);
    free(changed_json);
    db_close(db);
    return result;
}
