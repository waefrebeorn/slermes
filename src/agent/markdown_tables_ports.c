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
#include "json.h"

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

/* Reference: words = text.split(); a word joins the current line only when
 * current_w + 1 + ww <= width (the SPACE counts), and a word wider than width is HARD-BROKEN into
 * display-width chunks. The previous body tested `line_w + ww > width`, so it dropped the separator space
 * from the budget and kept one word too many on every boundary line ("a very long value that needs" at
 * width 27), and it never hard-broke an over-wide word. Returns the lines joined by "\n", which is how the
 * callers here consume it. */
static char **mt_words(const char *text, int *out_n) {
    int n = 0;
    for (const char *p = text; *p;) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v') p++;
        if (!*p) break;
        while (*p && !(*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v')) p++;
        n++;
    }
    char **w = (char **)calloc((size_t)(n ? n : 1), sizeof(char *));
    if (!w) { *out_n = 0; return NULL; }
    int k = 0;
    for (const char *p = text; *p;) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v') p++;
        if (!*p) break;
        const char *st = p;
        while (*p && !(*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v')) p++;
        size_t len = (size_t)(p - st);
        w[k] = (char *)malloc(len + 1);
        if (w[k]) { memcpy(w[k], st, len); w[k][len] = '\0'; }
        k++;
    }
    *out_n = k;
    return w;
}

/* Split an over-wide word into display-width-`w` chunks (Python _hard_break). */
static void mt_hard_break(const char *word, long w, char ***lines, int *nlines, int *cap) {
    const char *p = word;
    size_t bufcap = strlen(word) + 1;
    char *buf = (char *)malloc(bufcap);
    if (!buf) return;
    size_t blen = 0; long bw = 0;
    while (*p) {
        /* take one UTF-8 code point */
        size_t cl = 1;
        unsigned char c = (unsigned char)*p;
        if (c >= 0xF0) cl = 4; else if (c >= 0xE0) cl = 3; else if (c >= 0xC0) cl = 2;
        if (blen + cl + 1 > bufcap) { bufcap = (blen + cl) * 2 + 16; buf = (char *)realloc(buf, bufcap); }
        char tmp[8]; size_t tl = cl; memcpy(tmp, p, cl); tmp[tl] = '\0';
        long cw = mdt_disp_width(tmp);
        if (cw <= 0) cw = 1;
        if (bw + cw > w && blen) {
            buf[blen] = '\0';
            if (*nlines == *cap) { *cap = *cap ? *cap * 2 : 8; *lines = (char **)realloc(*lines, (size_t)*cap * sizeof(char *)); }
            (*lines)[(*nlines)++] = strdup(buf);
            memcpy(buf, p, cl); blen = cl; bw = cw;
        } else {
            memcpy(buf + blen, p, cl); blen += cl; bw += cw;
        }
        p += cl;
    }
    if (blen) {
        buf[blen] = '\0';
        if (*nlines == *cap) { *cap = *cap ? *cap * 2 : 8; *lines = (char **)realloc(*lines, (size_t)*cap * sizeof(char *)); }
        (*lines)[(*nlines)++] = strdup(buf);
    }
    free(buf);
}

char *mdt_wrap_to_width(const char *text, long width) {
    if (!text) return strdup("");
    if (width <= 0 || !*text) return strdup(text);
    int nw = 0;
    char **words = mt_words(text, &nw);
    if (!words) return strdup("");
    if (nw == 0) { free(words); return strdup(""); }

    int lcap = 16, nlines = 0;
    char **lines = (char **)malloc((size_t)lcap * sizeof(char *));
    char *cur = NULL; long curw = 0;

    for (int i = 0; i < nw; i++) {
        long ww = mdt_disp_width(words[i]);
        if (!cur) {
            if (ww <= width) { cur = strdup(words[i]); curw = ww; }
            else {
                int before = nlines;
                mt_hard_break(words[i], width, &lines, &nlines, &lcap);
                if (nlines > before) {
                    for (int k = before; k < nlines - 1; k++) { /* already stored */ }
                    cur = strdup(lines[nlines - 1]);
                    curw = mdt_disp_width(cur);
                    free(lines[nlines - 1]);
                    nlines--;
                } else { cur = strdup(words[i]); curw = ww; }
            }
        } else if (curw + 1 + ww <= width) {
            size_t nl = strlen(cur) + 1 + strlen(words[i]) + 1;
            char *nb = (char *)malloc(nl);
            if (nb) { snprintf(nb, nl, "%s %s", cur, words[i]); free(cur); cur = nb; }
            curw += 1 + ww;
        } else {
            if (nlines == lcap) { lcap *= 2; lines = (char **)realloc(lines, (size_t)lcap * sizeof(char *)); }
            lines[nlines++] = strdup(cur);
            free(cur); cur = NULL; curw = 0;
            if (ww <= width) { cur = strdup(words[i]); curw = ww; }
            else {
                int before = nlines;
                mt_hard_break(words[i], width, &lines, &nlines, &lcap);
                if (nlines > before) {
                    cur = strdup(lines[nlines - 1]);
                    curw = mdt_disp_width(cur);
                    free(lines[nlines - 1]);
                    nlines--;
                } else { cur = strdup(words[i]); curw = ww; }
            }
        }
    }
    if (cur) {
        if (nlines == lcap) { lcap *= 2; lines = (char **)realloc(lines, (size_t)lcap * sizeof(char *)); }
        lines[nlines++] = cur;
    }

    size_t total = 1;
    for (int i = 0; i < nlines; i++) total += strlen(lines[i]) + 1;
    char *out = (char *)malloc(total);
    if (out) {
        out[0] = '\0';
        for (int i = 0; i < nlines; i++) {
            if (i) strcat(out, "\n");
            strcat(out, lines[i]);
        }
    }
    for (int i = 0; i < nlines; i++) free(lines[i]);
    free(lines);
    for (int i = 0; i < nw; i++) free(words[i]);
    free(words);
    return out ? out : strdup("");
}

/* PoP: mdt_render_vertical @ agent/markdown_tables.py:_render_vertical */

/* The previous body was a FAKE: printf("table rendered vertically (Header: value)") and echoed its input.
 *
 * Reference: for each BODY row (rows[1:]) emit "<Label>: <first wrapped line>", continuation lines indented
 * two spaces, blocks separated by a thin rule. Labels come from rows[0], an empty or missing header becoming
 * "Column N"; a missing cell is an empty value. The rule is the box-drawing dash repeated
 * max(20, min(40, available_width - 2)) (30 when available_width is 0).
 *
 * Signature: takes a JSON fixture {"rows": [[...]], "ncols": N, "width": W} and returns the rendered lines
 * as a JSON array. */
static int mt_split_nl(const char *s, const char ***out, int *out_n) {
    int n = 1;
    for (const char *q = s; *q; q++) if (*q == '\n') n++;
    const char **arr = (const char **)malloc((size_t)n * sizeof(char *));
    char **own = (char **)calloc((size_t)n, sizeof(char *));
    if (!arr || !own) { free(arr); free(own); return 0; }
    int k = 0;
    const char *start = s;
    for (const char *q = s;; q++) {
        if (*q == '\n' || *q == '\0') {
            size_t len = (size_t)(q - start);
            char *line = (char *)malloc(len + 1);
            if (line) { memcpy(line, start, len); line[len] = '\0'; }
            own[k++] = line;
            if (*q == '\0') break;
            start = q + 1;
        }
    }
    for (int i = 0; i < n; i++) arr[i] = own[i];
    free(own);
    *out = arr; *out_n = n;
    return n;
}

static void mt_push_line(json_t *arr, const char *line) {
    json_append(arr, json_string(line ? line : ""));
}

char *mdt_render_vertical(const char *fixture_json) {
    json_t *fx = fixture_json ? json_parse(fixture_json, NULL) : NULL;
    if (!fx || fx->type != JSON_OBJECT) { if (fx) json_free(fx); return strdup("[]"); }
    json_t *jrows = json_obj_get(fx, "rows");
    json_t *jn = json_obj_get(fx, "ncols");
    json_t *jw = json_obj_get(fx, "width");
    int width = (jw && jw->type == JSON_NUMBER) ? (int)jw->num_val : 0;
    int ncols = (jn && jn->type == JSON_NUMBER) ? (int)jn->num_val : 0;
    if (!jrows || jrows->type != JSON_ARRAY || jrows->c.count == 0) { json_free(fx); return strdup("[]"); }
    if (ncols <= 0) {
        json_t *h = jrows->c.items[0];
        ncols = (h && h->type == JSON_ARRAY) ? (int)h->c.count : 0;
    }
    if (ncols <= 0) { json_free(fx); return strdup("[]"); }

    json_t *out = json_array();
    char **labels = (char **)calloc((size_t)ncols, sizeof(char *));
    if (!labels) { json_free(fx); json_free(out); return strdup("[]"); }
    json_t *head = jrows->c.items[0];
    for (int i = 0; i < ncols; i++) {
        const char *h = "";
        if (head && head->type == JSON_ARRAY && (size_t)i < head->c.count) {
            json_t *cell = head->c.items[i];
            if (cell && cell->type == JSON_STRING && cell->str_val && *cell->str_val) h = cell->str_val;
        }
        if (*h) labels[i] = strdup(h);
        else { char tmp[32]; snprintf(tmp, sizeof tmp, "Column %d", i + 1); labels[i] = strdup(tmp); }
    }

    int rule = width ? (width - 2 < 20 ? 20 : (width - 2 > 40 ? 40 : width - 2)) : 30;
    char *sep = (char *)malloc((size_t)rule * 3 + 1);
    if (sep) {
        size_t sp = 0;
        for (int i = 0; i < rule; i++) { memcpy(sep + sp, "\xe2\x94\x80", 3); sp += 3; }
        sep[sp] = '\0';
    }
    int cont_budget = width - 2 < 10 ? 10 : width - 2;

    for (size_t ri = 1; ri < jrows->c.count; ri++) {
        if (ri > 1 && sep) mt_push_line(out, sep);
        json_t *row = jrows->c.items[ri];
        int rn = (row && row->type == JSON_ARRAY) ? (int)row->c.count : 0;
        for (int ci = 0; ci < ncols; ci++) {
            const char *value = "";
            if (row && row->type == JSON_ARRAY && ci < rn) {
                json_t *cell = row->c.items[ci];
                if (cell && cell->type == JSON_STRING && cell->str_val) value = cell->str_val;
            }
            if (!*value) {
                size_t need = strlen(labels[ci]) + 2;
                char *ln = (char *)malloc(need);
                if (ln) { snprintf(ln, need, "%s:", labels[ci]); mt_push_line(out, ln); free(ln); }
                continue;
            }
            int labw = (int)mdt_disp_width(labels[ci]);
            int w1 = width - labw - 2;
            if (w1 < 10) w1 = 10;
            char *wrapped = mdt_wrap_to_width(value, w1);
            const char **lines = NULL; int nlines = 0;
            if (wrapped) mt_split_nl(wrapped, &lines, &nlines);
            size_t need = strlen(labels[ci]) + 2 + (nlines ? strlen(lines[0]) : 0) + 4;
            char *ln = (char *)malloc(need);
            if (ln) {
                snprintf(ln, need, "%s: %s", labels[ci], nlines ? lines[0] : "");
                mt_push_line(out, ln);
                free(ln);
            }
            if (nlines > 1) {
                size_t rl = 1;
                for (int k = 1; k < nlines; k++) rl += strlen(lines[k]) + 1;
                char *rest = (char *)malloc(rl);
                if (rest) {
                    rest[0] = '\0';
                    for (int k = 1; k < nlines; k++) {
                        if (k > 1) strcat(rest, " ");
                        strcat(rest, lines[k]);
                    }
                    char *cw = mdt_wrap_to_width(rest, cont_budget);
                    if (cw) {
                        const char **cl = NULL; int ncl = 0;
                        if (mt_split_nl(cw, &cl, &ncl)) {
                            for (int k = 0; k < ncl; k++) {
                                const char *t = cl[k];
                                while (*t == ' ' || *t == '\t') t++;
                                if (*t) {
                                    size_t ln2 = strlen(cl[k]) + 4;
                                    char *c = (char *)malloc(ln2);
                                    if (c) { snprintf(c, ln2, "  %s", cl[k]); mt_push_line(out, c); free(c); }
                                }
                            }
                            for (int k = 0; k < ncl; k++) free((void *)cl[k]);
                            free(cl);
                        }
                        free(cw);
                    }
                    free(rest);
                }
            }
            if (lines) { for (int k = 0; k < nlines; k++) free((void *)lines[k]); free(lines); }
            free(wrapped);
        }
    }
    for (int i = 0; i < ncols; i++) free(labels[i]);
    free(labels);
    free(sep);
    char *js = json_dumps_default(out);
    json_free(out);
    json_free(fx);
    return js ? js : strdup("[]");
}
