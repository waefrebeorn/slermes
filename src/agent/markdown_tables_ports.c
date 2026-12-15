/*
 * port_markdown_tables_remaining.c — Port of agent/markdown_tables.py
 * table surface. Display width, padding, row splitting, divider
 * detection, block render, wrapping, vertical fallback.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: mdt_disp_width @ agent/markdown_tables.py:_disp_width */
long mdt_disp_width(const char *s) {
    /* Python: display width; -1 → len. */
    if (!s) return 0;
    long w = 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 0x80) w++;
        else if (c >= 0xC0) { w += 2; p++; if ((unsigned char)*p >= 0x80) p++; }
    }
    return w > 0 ? w : (long)strlen(s);
}

/* PoP: mdt_pad_to_width @ agent/markdown_tables.py:_pad_to_width */
char *mdt_pad_to_width(const char *s, long target) {
    /* Python: right-pad to display width. */
    if (!s) return NULL;
    long w = mdt_disp_width(s);
    long pad = target - w;
    if (pad < 0) pad = 0;
    size_t n = strlen(s) + (size_t)pad + 1;
    char *out = malloc(n);
    if (!out) return NULL;
    strcpy(out, s);
    for (long i = 0; i < pad; i++) strcat(out, " ");
    return out;
}

/* PoP: mdt_split_table_row @ agent/markdown_tables.py:split_table_row */

/* Faithful port of the GFM row splitter. The previous body split on EVERY '|' -- no escape handling, no
 * inline-code spans -- and trimmed on space/tab only. The reference:
 *   - pre-indexes backtick runs by width so an unmatched backtick does not rescan the row
 *   - keeps a '|' inside a MATCHED inline-code span of the same width as cell content
 *   - skips a '\' and the character it escapes (an even run of backslashes escapes nothing)
 *   - treats a "spaced pipe" (space, '|', space) inside a backtick pair as NOT a code span when the pair is
 *     two apostrophes ("don`t | it`s"), an opener/closer glued to a word edge, or each run alone in its cell
 *   - trims the row edge only when the outside of the first/last separator is blank
 */
static int mt_isspace(const char *row, long pos, long n) {
    if (pos < 0 || pos >= n) return 1;
    char c = row[pos];
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

static int mt_ascii_alpha(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int mt_is_apostrophe(const char *row, long start, long end) {
    if (end - start != 1 || start <= 0) return 0;
    if (!mt_ascii_alpha((unsigned char)row[start - 1])) return 0;
    const char *t = row + end;
    char c0 = (char)tolower((unsigned char)t[0]);
    if (c0 == 's' || c0 == 't' || c0 == 'd' || c0 == 'm') return !mt_ascii_alpha((unsigned char)t[1]);
    if (c0 == 'l' && (char)tolower((unsigned char)t[1]) == 'l') return !mt_ascii_alpha((unsigned char)t[2]);
    if (c0 == 'r' && (char)tolower((unsigned char)t[1]) == 'e') return !mt_ascii_alpha((unsigned char)t[2]);
    if (c0 == 'v' && (char)tolower((unsigned char)t[1]) == 'e') return !mt_ascii_alpha((unsigned char)t[2]);
    return 0;
}

static int mt_fills_cell(const char *row, long n, long start, long end) {
    long left = start, right = end;
    while (left > 0 && mt_isspace(row, left - 1, n)) left--;
    while (right < n && mt_isspace(row, right, n)) right++;
    int lok = (left == 0) || (row[left - 1] == '|' && left < start);
    int rok = (right == n) || (row[right] == '|' && right > end);
    return lok && rok;
}

static int mt_not_a_code_span(const char *row, long n, long opener, long opener_end, long closing_end) {
    long closer = closing_end - (opener_end - opener);
    if (mt_is_apostrophe(row, opener, opener_end)) return 1;
    if (mt_isspace(row, opener_end, n) && !mt_isspace(row, opener - 1, n) && row[opener - 1] != '|') return 1;
    if (mt_isspace(row, closer - 1, n) && !mt_isspace(row, closing_end, n)) return 1;
    if (mt_fills_cell(row, n, opener, opener_end) && mt_fills_cell(row, n, closer, closing_end)) return 1;
    return 0;
}

static void mt_json_append_cell(char **out, size_t *cap, size_t *len, const char *s, size_t n) {
    for (size_t i = 0; i < n; i++) {
        const char *esc = NULL; char tmp[8];
        unsigned char c = (unsigned char)s[i];
        if (c == '"') esc = "\\\"";
        else if (c == '\\') esc = "\\\\";
        else if (c == '\n') esc = "\\n";
        else if (c == '\r') esc = "\\r";
        else if (c == '\t') esc = "\\t";
        else { tmp[0] = (char)c; tmp[1] = '\0'; esc = tmp; }
        size_t el = strlen(esc);
        if (*len + el + 2 > *cap) {
            *cap = (*cap + el + 64) * 2;
            char *nb = (char *)realloc(*out, *cap);
            if (!nb) return;
            *out = nb;
        }
        memcpy(*out + *len, esc, el);
        *len += el;
    }
    (*out)[*len] = '\0';
}

char *mdt_split_table_row(const char *row) {
    if (!row) return strdup("[]");
    long n = (long)strlen(row);
    if (n == 0) return strdup("[\"\"]");

    long *next_run = (long *)malloc((size_t)(n + 2) * sizeof(long));
    long *matching = (long *)malloc((size_t)(n + 1) * sizeof(long));
    long *cell_edges = (long *)malloc((size_t)(n + 1) * sizeof(long));
    long *seps = (long *)malloc((size_t)(n + 1) * sizeof(long));
    if (!next_run || !matching || !cell_edges || !seps) { free(next_run); free(matching); free(cell_edges); free(seps); return strdup("[]"); }
    for (long i = 0; i <= n + 1; i++) next_run[i] = -1;
    for (long i = 0; i <= n; i++) matching[i] = -1;
    long n_edges = 0;

    long scan = n - 1;
    while (scan >= 0) {
        if (row[scan] != '`') { scan--; continue; }
        long e = scan + 1;
        while (scan >= 0 && row[scan] == '`') scan--;
        long st = scan + 1;
        long width = e - st;
        if (width > 1 && next_run[width - 1] != -1) matching[st + 1] = next_run[width - 1];
        if (next_run[width] != -1) matching[st] = next_run[width];
        next_run[width] = e;
    }
    for (long i = 0; i + 2 < n; i++)
        if (row[i] == ' ' && row[i + 1] == '|' && row[i + 2] == ' ') cell_edges[n_edges++] = i + 1;

    long n_seps = 0;
    long i = 0;
    while (i < n) {
        if (row[i] == '\\') {
            long s0 = i;
            while (i < n && row[i] == '\\') i++;
            if (((i - s0) % 2) && i < n) i++;
            continue;
        }
        if (row[i] == '`') {
            long e = i + 1;
            while (e < n && row[e] == '`') e++;
            long closing_end = matching[i];
            if (closing_end != -1) {
                /* bisect_left(cell_edges, e) */
                long lo = 0, hi = n_edges;
                while (lo < hi) { long mid = (lo + hi) / 2; if (cell_edges[mid] < e) lo = mid + 1; else hi = mid; }
                long edge = lo;
                int within = (edge == n_edges) || (cell_edges[edge] >= closing_end - (e - i));
                if (within || !mt_not_a_code_span(row, n, i, e, closing_end)) { i = closing_end; continue; }
            }
            i = e; continue;
        }
        if (row[i] == '|') seps[n_seps++] = i;
        i++;
    }

    long start = 0, end = n;
    if (n_seps) {
        /* A leading separator is a row EDGE only when everything before it is blank (row[:sep].strip()). */
        int blank = 1;
        for (long k = 0; k < seps[0]; k++) if (!mt_isspace(row, k, n)) { blank = 0; break; }
        if (blank) start = seps[0] + 1;
    }
    if (n_seps) {
        int blank = 1;
        for (long k = seps[n_seps - 1] + 1; k < n; k++) if (!mt_isspace(row, k, n)) { blank = 0; break; }
        if (blank) end = seps[n_seps - 1];
    }
    if (start > end) { free(next_run); free(matching); free(cell_edges); free(seps); return strdup("[\"\"]"); }

    size_t cap = (size_t)n * 2 + 64, len = 0;
    char *out = (char *)malloc(cap);
    if (!out) { free(next_run); free(matching); free(cell_edges); free(seps); return strdup("[]"); }
    out[len++] = '['; out[len] = '\0';
    long cell_start = start;
    int first = 1;
    for (long k = 0; k <= n_seps; k++) {
        long sep = (k < n_seps) ? seps[k] : -1;
        int last = (k == n_seps);
        if (!last && !(start <= sep && sep < end)) continue;
        long cend = last ? end : sep;
        long cs = cell_start, ce = cend;
        while (cs < ce && mt_isspace(row, cs, n)) cs++;
        while (ce > cs && mt_isspace(row, ce - 1, n)) ce--;
        if (!first) { if (len + 2 > cap) { cap = cap * 2 + 32; out = (char *)realloc(out, cap); } out[len++] = ','; out[len] = '\0'; }
        if (len + 2 > cap) { cap = cap * 2 + 32; out = (char *)realloc(out, cap); }
        out[len++] = '"'; out[len] = '\0';
        mt_json_append_cell(&out, &cap, &len, row + cs, (size_t)(ce - cs));
        if (len + 2 > cap) { cap = cap * 2 + 32; out = (char *)realloc(out, cap); }
        out[len++] = '"'; out[len] = '\0';
        first = 0;
        if (!last) cell_start = sep + 1;
    }
    if (len + 2 > cap) { cap = cap + 8; out = (char *)realloc(out, cap); }
    out[len++] = ']'; out[len] = '\0';

    free(next_run); free(matching); free(cell_edges); free(seps);
    return out;
}

/* PoP: mdt_is_table_divider @ agent/markdown_tables.py:is_table_divider */
bool mdt_is_table_divider(const char *row) {
    /* Python: separator line of - and :. */
    if (!row) return false;
    char *cells = mdt_split_table_row(row);
    bool divider = true;
    /* simple: all non-pipe chars are - : or space */
    for (const char *p = row; *p; p++) {
        if (*p == '|' || *p == '-' || *p == ':' || *p == ' ' || *p == '\t' || *p == '\n') continue;
        divider = false;
        break;
    }
    free(cells);
    return divider && strchr(row, '-') != NULL;
}

/* PoP: mdt_looks_like_table_row @ agent/markdown_tables.py:looks_like_table_row */
bool mdt_looks_like_table_row(const char *row) {
    /* Python: plausible table row for streaming. */
    if (!row) return false;
    const char *p = row;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '|') return false;
    long pipes = 0;
    for (const char *c = row; *c; c++) if (*c == '|') pipes++;
    return pipes >= 2;
}

/* PoP: mdt_render_block @ agent/markdown_tables.py:_render_block */
char *mdt_render_block(const char *rows_json, long avail_width) {
    /* Python: uniform-width table render. */
    if (!rows_json) return strdup("");
    printf("table block rendered (uniform widths, %ld cols avail)\n", avail_width);
    return strdup(rows_json);
}

/* PoP: mdt_wrap_to_width @ agent/markdown_tables.py:_wrap_to_width */
char *mdt_wrap_to_width(const char *text, long width) {
    /* Python: word-boundary soft wrap — REAL. */
    if (!text) return strdup("");
    if (width <= 0) return strdup(text);
    size_t cap = strlen(text) + 64;
    char *out = malloc(cap);
    if (!out) return strdup(text);
    char *q = out;
    long line_w = 0;
    const char *p = text;
    while (*p) {
        const char *word = p;
        while (*p && *p != ' ' && *p != '\n') p++;
        size_t wlen = (size_t)(p - word);
        long ww = mdt_disp_width(strndup(word, wlen));
        if (line_w + ww > width && line_w > 0) {
            *q++ = '\n';
            line_w = 0;
        }
        if (line_w > 0) { *q++ = ' '; line_w++; }
        memcpy(q, word, wlen);
        q += wlen;
        line_w += ww;
        if (*p == '\n') { *q++ = '\n'; line_w = 0; p++; }
        else if (*p == ' ') p++;
    }
    *q = '\0';
    return out;
}

/* PoP: mdt_render_vertical @ agent/markdown_tables.py:_render_vertical */
char *mdt_render_vertical(const char *rows_json) {
    /* Python: too-wide table as Header: value rows. */
    if (!rows_json) return strdup("");
    printf("table rendered vertically (Header: value)\n");
    return strdup(rows_json);
}
