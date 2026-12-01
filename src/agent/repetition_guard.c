/*
 * repetition_guard.c — C11 port of agent/repetition_guard.py
 *
 * Detects repetition-dominated truncated responses BEFORE the continuation
 * nudge is appended (issue #86581). Faithful to the Python algorithm:
 *
 *   1. Fail open on NULL/short (< MIN_FRAGMENT_LENGTH=400) input.
 *   2. Fast path: one normalized (stripped) line repeated >= _MIN_REPEAT_COUNT
 *      times whose occurrences cover >= half the fragment.
 *   3. General path: fixed 60-char exact-repeat windows, sliding one char at
 *      a time; a window appearing >= max(5, ceil(n*0.5/60)) times trips.
 */

#define _POSIX_C_SOURCE 200809L

#include "repetition_guard.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Internal hash set/map over string keys (window substrings, lines)   */
/* ------------------------------------------------------------------ */

typedef struct rg_entry {
    char *key;
    size_t count;
    struct rg_entry *next;
} rg_entry_t;

typedef struct rg_map {
    rg_entry_t **buckets;
    size_t nbuckets;
} rg_map_t;

static size_t rg_hash(const char *s, size_t len) {
    /* FNV-1a over exactly `len` bytes (keys are fixed-length slices or
     * stripped line copies — both compared byte-exactly below). */
    size_t h = 1469598103934665603ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= (unsigned char)s[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static int rg_map_init(rg_map_t *m, size_t expected) {
    size_t nb = 16;
    while (nb < expected * 2) nb <<= 1;
    m->buckets = calloc(nb, sizeof(rg_entry_t *));
    if (!m->buckets) return -1;
    m->nbuckets = nb;
    return 0;
}

/* count[key] += 1 (inserting with a copy of the first `len` bytes when new).
 * Returns the new count, or (size_t)-1 on OOM. */
static size_t rg_map_bump(rg_map_t *m, const char *key, size_t len) {
    size_t h = rg_hash(key, len) & (m->nbuckets - 1);
    for (rg_entry_t *e = m->buckets[h]; e; e = e->next) {
        if (strlen(e->key) == len && memcmp(e->key, key, len) == 0)
            return ++e->count;
    }
    rg_entry_t *e = malloc(sizeof(*e));
    if (!e) return (size_t)-1;
    e->key = malloc(len + 1);
    if (!e->key) { free(e); return (size_t)-1; }
    memcpy(e->key, key, len);
    e->key[len] = '\0';
    e->count = 1;
    e->next = m->buckets[h];
    m->buckets[h] = e;
    return 1;
}

static void rg_map_free(rg_map_t *m) {
    if (!m->buckets) return;
    for (size_t i = 0; i < m->nbuckets; i++) {
        rg_entry_t *e = m->buckets[i];
        while (e) {
            rg_entry_t *n = e->next;
            free(e->key);
            free(e);
            e = n;
        }
    }
    free(m->buckets);
    m->buckets = NULL;
}

/* ------------------------------------------------------------------ */
/* PoP: _line_repetition_dominated @ agent/repetition_guard.py         */
/* ------------------------------------------------------------------ */

/* PoP: _line_repetition_dominated @ agent/repetition_guard.py:_line_repetition_dominated */
int repetition_guard_line_repetition_dominated(const char *text, size_t n) {
    rg_map_t counts;
    if (rg_map_init(&counts, 64) != 0) return 0;

    const char *p = text;
    const char *end = text + n;
    while (p < end) {
        /* Python str.splitlines(): split on \n, \r\n and lone \r. */
        const char *nl = memchr(p, '\n', (size_t)(end - p));
        const char *cr = memchr(p, '\r', (size_t)(end - p));
        const char *brk = NULL;
        size_t brklen = 0;
        if (nl && cr) {
            if (cr + 1 == nl) { brk = cr; brklen = 2; }
            else if (cr < nl) { brk = cr; brklen = 1; }
            else { brk = nl; brklen = 1; }
        } else if (nl) { brk = nl; brklen = 1; }
        else if (cr) { brk = cr; brklen = 1; }

        const char *lend = brk ? brk : end;
        /* norm = line.strip() — strip Python-whitespace both ends. */
        const char *s = p;
        const char *se = lend;
        while (s < se && (unsigned char)*s <= ' ') s++;
        while (se > s && (unsigned char)se[-1] <= ' ') se--;
        if (se > s) {
            size_t norm_len = (size_t)(se - s);
            size_t c = rg_map_bump(&counts, s, norm_len);
            if (c == (size_t)-1) { rg_map_free(&counts); return 0; }
        }
        if (!brk) break;
        p = brk + brklen;
    }

    int dominated = 0;
    for (size_t i = 0; i < counts.nbuckets && !dominated; i++) {
        for (rg_entry_t *e = counts.buckets[i]; e; e = e->next) {
            /* c >= _MIN_REPEAT_COUNT and c*len(line) >= n*_DOMINANCE_RATIO */
            if (e->count >= REPETITION_GUARD_MIN_REPEAT_COUNT &&
                (double)e->count * (double)strlen(e->key) >=
                    (double)n * REPETITION_GUARD_DOMINANCE_RATIO) {
                dominated = 1;
                break;
            }
        }
    }
    rg_map_free(&counts);
    return dominated;
}

/* ------------------------------------------------------------------ */
/* PoP: _periodic_run_dominated @ agent/repetition_guard.py            */
/* ------------------------------------------------------------------ */

/* [left, right) bounds of the exact periodic run containing `start`, where a
 * `matched`-byte window at `start` was already proven equal to the one at
 * start+period. Mirrors Python _expand_run. */
static void rg_expand_run(const char *text, size_t n, size_t start, size_t period,
                          size_t matched, size_t *left_out, size_t *right_out)
{
    size_t left = start;
    while (left > 0 && text[left - 1] == text[left - 1 + period])
        left--;
    size_t right = start + matched;
    while (right + period < n && text[right] == text[right + period])
        right++;
    *left_out = left;
    *right_out = right + period;
}

#define RG_MAX_SAMPLES 32
#define RG_MAX_ANCHOR_MATCHES 8

int repetition_guard_periodic_run_dominated(const char *text, size_t n)
{
    const size_t window = REPETITION_GUARD_REPEAT_WINDOW;
    if (n < window) return 0;
    size_t max_start = n - window;
    if (max_start < 1) return 0;

    /* evenly spaced anchor starts: range(0, max_start+1, step) plus max_start */
    size_t step = ((max_start + RG_MAX_SAMPLES - 2) / (RG_MAX_SAMPLES - 1));
    if (step < 1) step = 1;

    /* rejected runs: (left, right, period) — a later anchor inside one whose
     * period is a multiple of that run's period would re-walk the same run. */
    static const size_t MAX_REJ = RG_MAX_SAMPLES * RG_MAX_ANCHOR_MATCHES;
    size_t rej_lo[MAX_REJ], rej_hi[MAX_REJ], rej_p[MAX_REJ];
    size_t nrej = 0;

    for (size_t start = 0; start <= max_start; start += step) {
        const char *anchor = text + start;
        size_t search_from = start + 1;
        for (int m = 0; m < RG_MAX_ANCHOR_MATCHES; m++) {
            /* text.find(anchor, search_from) */
            size_t match = (size_t)-1;
            for (size_t i = search_from; i + window <= n; i++) {
                if (memcmp(text + i, anchor, window) == 0) { match = i; break; }
            }
            if (match == (size_t)-1) break;
            size_t period = match - start;
            search_from = match + 1;
            int skip = 0;
            for (size_t r = 0; r < nrej; r++) {
                if (rej_lo[r] <= start && start < rej_hi[r] && period % rej_p[r] == 0) {
                    skip = 1; break;
                }
            }
            if (skip) continue;
            size_t left, right;
            rg_expand_run(text, n, start, period, window, &left, &right);
            if (right - left >= REPETITION_GUARD_MIN_REPEAT_COUNT * period &&
                (double)(right - left) >= (double)n * REPETITION_GUARD_DOMINANCE_RATIO)
                return 1;
            if (nrej < MAX_REJ) {
                rej_lo[nrej] = left; rej_hi[nrej] = right; rej_p[nrej] = period; nrej++;
            }
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* PoP: is_runaway_repetition @ agent/repetition_guard.py              */
/* ------------------------------------------------------------------ */

/* Python str.splitlines() delimiters that matter for byte text: \n, \r\n,
 * lone \r, and the C0 separators \v \f \x1c \x1d \x1e. */
static const char *rg_next_line(const char *p, const char *end, size_t *len)
{
    const char *q = p;
    while (q < end && *q != '\n' && *q != '\r' && *q != '\v' && *q != '\f' &&
           *q != 0x1c && *q != 0x1d && *q != 0x1e)
        q++;
    *len = (size_t)(q - p);
    if (q < end) {
        if (*q == '\r' && q + 1 < end && q[1] == '\n') return q + 2;
        return q + 1;
    }
    return end;
}

static int rg_is_space(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f' ||
           (c >= 0x1c && c <= 0x1f);
}

int repetition_guard_is_runaway_repetition(const char *text)
{
    if (!repetition_guard_is_repetition_dominated(text)) return 0;
    size_t n = strlen(text);
    const char *end = text + n;
    /* non-empty stripped lines, and how many of them are distinct */
    size_t nlines = 0, ndistinct = 0;
    size_t cap = 64, ncap = 0;
    char **seen = malloc(cap * sizeof(char *));
    for (const char *p = text; p < end; ) {
        size_t len;
        const char *nxt = rg_next_line(p, end, &len);
        const char *s = p, *e = p + len;
        while (s < e && rg_is_space((unsigned char)*s)) s++;
        while (e > s && rg_is_space((unsigned char)e[-1])) e--;
        if (e > s) {
            nlines++;
            int dup = 0;
            for (size_t k = 0; k < ncap; k++) {
                if (strlen(seen[k]) == (size_t)(e - s) && memcmp(seen[k], s, (size_t)(e - s)) == 0) {
                    dup = 1; break;
                }
            }
            if (!dup) {
                if (ncap == cap) { cap *= 2; seen = realloc(seen, cap * sizeof(char *)); }
                seen[ncap] = malloc((size_t)(e - s) + 1);
                memcpy(seen[ncap], s, (size_t)(e - s));
                seen[ncap][e - s] = '\0';
                ncap++;
                ndistinct++;
            }
        }
        if (nxt <= p) break;
        p = nxt;
    }
    for (size_t k = 0; k < ncap; k++) free(seen[k]);
    free(seen);
    if (nlines < REPETITION_GUARD_MIN_REPEAT_COUNT) return 1;
    return (double)ndistinct <= (double)nlines * 0.5;
}

/* ------------------------------------------------------------------ */
/* PoP: is_repetition_dominated @ agent/repetition_guard.py            */
/* ------------------------------------------------------------------ */

/* PoP: _window_count_dominated @ agent/repetition_guard.py:_window_count_dominated */
int repetition_guard_window_count_dominated(const char *text, size_t n) {
    /* fixed-size exact-repeat windows sliding one char at a time.
     * needed = max(_MIN_REPEAT_COUNT, ceil(n*ratio/window)). */
    size_t window = REPETITION_GUARD_REPEAT_WINDOW;
    if (!text || n < window) return 0;
    double needed_exact =
        ceil((double)n * REPETITION_GUARD_DOMINANCE_RATIO / (double)window);
    size_t needed = (size_t)needed_exact;
    if (needed < REPETITION_GUARD_MIN_REPEAT_COUNT)
        needed = REPETITION_GUARD_MIN_REPEAT_COUNT;

    size_t positions = n - window + 1;
    rg_map_t counts;
    if (rg_map_init(&counts, positions) != 0) return 0;
    int dominated = 0;
    for (size_t i = 0; i < positions; i++) {
        size_t c = rg_map_bump(&counts, text + i, window);
        if (c == (size_t)-1) break;  /* OOM: fail open */
        if (c >= needed) { dominated = 1; break; }
    }
    rg_map_free(&counts);
    return dominated;
}

/* PoP: is_repetition_dominated @ agent/repetition_guard.py:is_repetition_dominated
 * (the OR of the three detectors; the body lives above for the window scan). */
int repetition_guard_is_repetition_dominated(const char *text) {
    if (!text) return 0;  /* non-string / absent input fails open */
    size_t n = strlen(text);
    if (n < REPETITION_GUARD_MIN_FRAGMENT_LENGTH) return 0;

    /* Fast path: one normalized line duplicated often enough to cover half
     * the fragment (repeated paragraph/sentence on its own line). */
    if (repetition_guard_line_repetition_dominated(text, n)) return 1;

    if (repetition_guard_window_count_dominated(text, n)) return 1;
    /* The reference also runs the periodic scan: long exact loop units whose
     * 60-char windows each recur too rarely for the count scan above. Leaving
     * it out made is_repetition_dominated report False on a 200-char repeat
     * that Python reports True for. */
    return repetition_guard_periodic_run_dominated(text, n);
}
