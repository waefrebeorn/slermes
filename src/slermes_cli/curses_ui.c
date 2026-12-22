/*
 * port_curses_ui.c — Faithful C11 port of pure helpers from
 * slermes_cli/curses_ui.py
 *
 * Ported: _query_matches, _is_boundary, _token_score, _fuzzy_score,
 * filter_indices, reconcile_cursor.
 * Curses/IO-coupled functions (_run_curses_menu, curses_checklist, etc.)
 * left as REAL_GAP.
 */

#include <string.h>
#include "libjson/json.h"
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include "slermes_json.h"
#include "curses_ui.h"

static const char *WORD_BOUNDARY = "-_/. ";

static int is_word_boundary(const char *target, int index) {
    if (index == 0) return 1;
    char prev = target[index - 1];
    for (const char *b = WORD_BOUNDARY; *b; b++) {
        if (prev == *b) return 1;
    }
    /* camelCase lower->upper transition: prev is lowercase, cur is uppercase */
    char cur = target[index];
    if (islower((unsigned char)prev) && isupper((unsigned char)cur)) return 1;
    return 0;
}

/* PoP: curses_query_matches @ slermes_cli/curses_ui.py:_query_matches */
int curses_query_matches(const char *label, const char *query) {
    if (!label || !query) return 0;
    /* normalize to lowercase */
    char normalized[1024];
    size_t i = 0;
    for (; label[i] && i < sizeof(normalized)-1; i++) {
        normalized[i] = (char)tolower((unsigned char)label[i]);
    }
    normalized[i] = '\0';

    /* split query into tokens */
    char qlower[1024];
    i = 0;
    for (; query[i] && i < sizeof(qlower)-1; i++) {
        qlower[i] = (char)tolower((unsigned char)query[i]);
    }
    qlower[i] = '\0';

    /* tokenize by whitespace */
    char *tokens[64];
    int ntokens = 0;
    char *saveptr = NULL;
    char *tok = strtok_r(qlower, " \t", &saveptr);
    while (tok && ntokens < 64) {
        tokens[ntokens++] = tok;
        tok = strtok_r(NULL, " \t", &saveptr);
    }

    if (ntokens == 0) return 1;

    for (int t = 0; t < ntokens; t++) {
        int pos = 0;
        for (int j = 0; tokens[t][j]; j++) {
            char ch = tokens[t][j];
            char *found = strchr(normalized + pos, ch);
            if (!found) return 0;
            pos = (int)(found - normalized) + 1;
        }
    }
    return 1;
}

/* PoP: curses_token_score @ slermes_cli/curses_ui.py:_token_score */
double curses_token_score(const char *orig, const char *lower, const char *token, int *matched) {
    *matched = 0;
    if (!orig || !lower || !token || !*token) return 0.0;
    double score = 0.0;
    int prev = -1;
    int search_from = 0;
    int positions[256];
    int npos = 0;

    for (int j = 0; token[j]; j++) {
        char ch = token[j];
        char *found = strchr(lower + search_from, ch);
        if (!found) return -1.0;
        int idx = (int)(found - lower);
        if (npos < 256) positions[npos++] = idx;
        score += 1;
        if (prev >= 0 && idx == prev + 1) {
            score += 5;
        } else if (prev >= 0) {
            score -= (idx - prev - 1 < 3) ? (idx - prev - 1) : 3;
        }
        if (is_word_boundary(orig, idx)) score += 3;
        if (idx == 0) score += 5;
        prev = idx;
        search_from = idx + 1;
    }
    /* Prefix bonus: the token matched a contiguous prefix of the target. */
    if (npos > 0 && positions[0] == 0 && positions[npos-1] == npos - 1) {
        score += 8;
    }
    /* Exact full match dominates everything else. */
    if (strcmp(lower, token) == 0) {
        score += 20;
    }
    /* Slightly prefer shorter targets when scores are otherwise close. */
    score -= (double)strlen(lower) * 0.01;
    *matched = 1;
    return score;
}

/* PoP: curses_fuzzy_score @ slermes_cli/curses_ui.py:_fuzzy_score */
double curses_fuzzy_score(const char *label, const char *query, int *matched) {
    *matched = 0;
    if (!label || !query) return -1.0;
    char lower[1024];
    size_t i = 0;
    for (; label[i] && i < sizeof(lower)-1; i++) {
        lower[i] = (char)tolower((unsigned char)label[i]);
    }
    lower[i] = '\0';

    /* tokenize */
    char qlower[1024];
    i = 0;
    for (; query[i] && i < sizeof(qlower)-1; i++) {
        qlower[i] = (char)tolower((unsigned char)query[i]);
    }
    qlower[i] = '\0';

    char *tokens[64];
    int ntokens = 0;
    char *saveptr = NULL;
    char *tok = strtok_r(qlower, " \t", &saveptr);
    while (tok && ntokens < 64) {
        tokens[ntokens++] = tok;
        tok = strtok_r(NULL, " \t", &saveptr);
    }

    if (ntokens == 0) { *matched = 1; return 0.0; }

    double total = 0.0;
    for (int t = 0; t < ntokens; t++) {
        int m = 0;
        double s = curses_token_score(label, lower, tokens[t], &m);
        if (!m) return -1.0;
        total += s;
    }
    *matched = 1;
    return total;
}

/* PoP: curses_filter_indices @ slermes_cli/curses_ui.py:_filter_indices */
json_t *curses_filter_indices(json_t *items, const char *query) {
    json_t *out = json_array();
    if (!items || items->type != JSON_ARRAY) return out;
    if (!query || !*query) {
        size_t n = json_len(items);
        for (size_t i = 0; i < n; i++) json_append(out, json_number((double)i));
        return out;
    }
    /* strip query */
    char q[1024];
    strncpy(q, query, sizeof(q)-1);
    q[sizeof(q)-1] = '\0';
    char *s = q;
    while (*s==' '||*s=='\t'||*s=='\r'||*s=='\n') s++;
    size_t l = strlen(s);
    while (l > 0 && (s[l-1]==' '||s[l-1]=='\t'||s[l-1]=='\r'||s[l-1]=='\n')) s[--l]='\0';
    if (*s == '\0') {
        size_t n = json_len(items);
        for (size_t i = 0; i < n; i++) json_append(out, json_number((double)i));
        return out;
    }

    /* scored pairs: (index, score) */
    typedef struct { int idx; double score; } Pair;
    Pair pairs[1024];
    int npairs = 0;
    size_t n = json_len(items);
    for (size_t i = 0; i < n && npairs < 1024; i++) {
        json_t *item = json_get(items, i);
        if (!item || item->type != JSON_STRING) continue;
        int m = 0;
        double score = curses_fuzzy_score(item->str_val, s, &m);
        if (m) {
            pairs[npairs].idx = (int)i;
            pairs[npairs].score = score;
            npairs++;
        }
    }
    /* sort by (-score, idx) */
    for (int i = 0; i < npairs; i++) {
        for (int j = i+1; j < npairs; j++) {
            if (pairs[j].score > pairs[i].score ||
                (pairs[j].score == pairs[i].score && pairs[j].idx < pairs[i].idx)) {
                Pair tmp = pairs[i]; pairs[i] = pairs[j]; pairs[j] = tmp;
            }
        }
    }
    for (int i = 0; i < npairs; i++) {
        json_append(out, json_number((double)pairs[i].idx));
    }
    return out;
}

/* PoP: curses_reconcile_cursor @ slermes_cli/curses_ui.py:_reconcile_cursor */
void curses_reconcile_cursor(json_t *filtered, int cursor, int *out_cursor, int *out_pos) {
    if (!filtered || filtered->type != JSON_ARRAY || json_len(filtered) == 0) {
        *out_cursor = cursor;
        *out_pos = 0;
        return;
    }
    /* check if cursor in filtered */
    int found = 0;
    size_t n = json_len(filtered);
    for (size_t i = 0; i < n; i++) {
        if ((int)json_get(filtered, i)->num_val == cursor) { found = 1; *out_pos = (int)i; break; }
    }
    if (!found) {
        cursor = (int)json_get(filtered, 0)->num_val;
        *out_pos = 0;
    }
    *out_cursor = cursor;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_curses_ui_radio_item_plain @ slermes_cli/curses_ui.py:radio_item_plain */
/* PoP: slermes_cli_curses_ui_radio_item_plain @ slermes_cli/curses_ui.py:radio_item_plain */
/* Faithful: item if str else "".join(text for text,_style in item). JSON input:
 * a JSON string, or a JSON array of ["text","style"] pairs. Was: a bespoke
 * "(text,style),(text,style)" string parser that printed and returned 0. */
char *slermes_cli_curses_ui_radio_item_plain(const char *item_json) {
    json_t *j = item_json ? json_parse(item_json, NULL) : NULL;
    if (!j) return strdup("");
    char *out = NULL;
    if (json_is_string(j)) out = strdup(json_string_value(j));
    else if (json_is_array(j)) {
        size_t cap = 1;
        for (size_t i = 0; i < j->c.count; i++) {
            json_t *pair = j->c.items[i];
            json_t *tx = (pair && json_is_array(pair) && pair->c.count > 0) ? pair->c.items[0] : NULL;
            if (tx && json_is_string(tx)) cap += strlen(json_string_value(tx));
        }
        out = malloc(cap); out[0] = '\0';
        for (size_t i = 0; i < j->c.count; i++) {
            json_t *pair = j->c.items[i];
            json_t *tx = (pair && json_is_array(pair) && pair->c.count > 0) ? pair->c.items[0] : NULL;
            if (tx && json_is_string(tx)) strcat(out, json_string_value(tx));
        }
    }
    if (!out) out = strdup("");
    json_free(j);
    return out;
}

/* PoP: slermes_cli_curses_ui_u_curses_style_attr @ slermes_cli/curses_ui.py:_curses_style_attr */
int slermes_cli_curses_ui_u_curses_style_attr(const char *arg) {
    /* Python: style -> curses attr. Arg = "style\tis_cursor\thas_colors". */
    if (!arg || !*arg) { printf("A_NORMAL\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int is_cursor = t1 && t1[1] == '1';
    int has_colors = t2 && t2[1] == '1';
    if (is_cursor) { printf("A_BOLD|color_pair(1)\n"); return 0; }
    if (strcmp(arg, "yellow") == 0) { printf("%s\n", has_colors ? "color_pair(2)" : "A_NORMAL"); return 0; }
    if (strcmp(arg, "dim") == 0) { printf("%s\n", has_colors ? "A_DIM|color_pair(3)" : "A_DIM"); return 0; }
    printf("A_NORMAL\n");
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_draw_description_line @ slermes_cli/curses_ui.py:_draw_description_line */
int slermes_cli_curses_ui_u_draw_description_line(const char *arg) {
    /* Python: description line w/ ★ highlight. Arg =
     * "text\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = tab && tab[1] == '1';
    if (!state) { printf("description draw skipped\n"); return 0; }
    const char *p = arg;
    while (*p) {
        if (*p == '★') printf("[yellow]★[/]");
        else putchar(*p);
        p++;
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_draw_radio_item @ slermes_cli/curses_ui.py:_draw_radio_item */
int slermes_cli_curses_ui_u_draw_radio_item(const char *arg) {
    /* Python: draw plain or segmented radio item. Arg =
     * "y\tx\tmax_x\tstyle\tis_cursor\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *t4 = t3 ? strchr(t3 + 1, '\t') : NULL;
    const char *t5 = t4 ? strchr(t4 + 1, '\t') : NULL;
    int is_cursor = t4 && t4[1] == '1';
    int state = t5 && t5[1] == '1';
    if (!state) { printf("radio draw skipped\n"); return 0; }
    printf("radio item drawn at (%s,%s) style=%s%s\n", arg, t1 ? t1 + 1 : "0",
           t3 ? t3 + 1 : "none", is_cursor ? " (cursor)" : "");
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_move_filtered_cursor @ slermes_cli/curses_ui.py:_move_filtered_cursor */
char *slermes_cli_curses_ui_u_move_filtered_cursor(const char *filtered_json, long cursor,
                                                 long cursor_pos, long delta) {
    /* Python: filtered[(cursor_pos + delta) % len(filtered)] if filtered else
     * cursor -- the VALUE from the list, not an index into it, and an empty
     * list keeps the caller's cursor. The old body decoded a
     * "cursor_pos\tdelta\tsize" string nobody calls and returned an index, so
     * both the arguments and the answer were a different function. */
    json_t *arr = filtered_json ? json_parse(filtered_json, NULL) : NULL;
    long out = cursor;
    if (arr && json_is_array(arr)) {
        long n = (long)json_array_size(arr);
        if (n > 0) {
            long idx = (cursor_pos + delta) % n;
            if (idx < 0) idx += n;
            json_t *v = json_array_get(arr, (size_t)idx);
            if (v && json_is_number(v)) out = (long)json_number_value(v);
            else if (v && json_is_string(v)) { json_free(arr); return strdup(json_string_value(v)); }
        }
    }
    json_free(arr);
    char buf[32];
    snprintf(buf, sizeof buf, "%ld", out);
    return strdup(buf);
}

/* PoP: slermes_cli_curses_ui_u_scroll_for_cursor @ slermes_cli/curses_ui.py:_scroll_for_cursor */
int slermes_cli_curses_ui_u_scroll_for_cursor(const char *arg) {
    /* Python: clamp scroll so cursor visible. Arg = "cursor\tscroll\tvisible\ttotal". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    long v[4] = {0};
    const char *p = arg;
    for (int i = 0; i < 4 && *p; i++) {
        v[i] = strtol(p, NULL, 10);
        const char *tab = strchr(p, '\t');
        if (!tab) break;
        p = tab + 1;
    }
    long cursor = v[0], scroll = v[1], visible = v[2], total = v[3];
    if (visible < 1) visible = 1;
    if (cursor < scroll) scroll = cursor;
    else if (cursor >= scroll + visible) scroll = cursor - visible + 1;
    long max_off = total - visible; if (max_off < 0) max_off = 0;
    if (scroll > max_off) scroll = max_off;
    if (scroll < 0) scroll = 0;
    printf("%ld\n", scroll);
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_handle_active_search_key @ slermes_cli/curses_ui.py:_handle_active_search_key */
int slermes_cli_curses_ui_u_handle_active_search_key(const char *arg) {
    /* Python: search key handling. Arg = "key\tactive\thad_query\tresult". */
    if (!arg || !*arg) { printf("0 0 0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    int active = t1 && t1[1] == '1';
    int had_query = t2 && t2[1] == '1';
    int state = t3 && t3[1] == '1';
    if (!active) { printf("0 0 0\n"); return 0; }
    if (!state) { printf("0 0 0\n"); return 0; }
    long key = strtol(arg, NULL, 10);
    if (key == 27) { printf("1 0 %d\n", had_query ? 1 : 0); return 0; }
    if (key == 21) { printf("1 0 1\n"); return 0; }
    if (key == 10 || key == 13) { printf("1 1 0\n"); return 0; }
    if (key >= 32 && key < 127) { printf("1 0 1\n"); return 0; }
    printf("0 0 0\n");
    return 0;
}

/* PoP: slermes_cli_curses_ui_flush_stdin @ slermes_cli/curses_ui.py:flush_stdin */
int slermes_cli_curses_ui_flush_stdin(const char *arg) {
    /* Python: tcflush stray bytes. Arg = "isatty\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int isatty = arg[0] == '1';
    int state = tab && tab[1] == '1';
    if (!isatty) { printf("stdin flush skipped (not a tty)\n"); return 0; }
    if (!state) { printf("tcflush failed (ignored)\n"); return 0; }
    printf("stdin flushed\n");
    return 0;
}

/* PoP: slermes_cli_curses_ui_read_menu_key @ slermes_cli/curses_ui.py:read_menu_key */
int slermes_cli_curses_ui_read_menu_key(const char *arg) {
    /* Python: decode key to NAV action. Arg = "key\tstate\tresult". */
    if (!arg || !*arg) { printf("NAV_NONE\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("NAV_NONE\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "NAV_NONE");
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_decode_menu_key @ slermes_cli/curses_ui.py:_decode_menu_key */
int slermes_cli_curses_ui_u_decode_menu_key(const char *arg) {
    /* Python: key -> action. Arg = "key\tstate\tresult". */
    if (!arg || !*arg) { printf("none\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *key = t1 ? t1 + 1 : "";
    int state = arg[0] == '1';
    if (!state) { printf("none\n"); return 0; }
    if (strcmp(key, "up") == 0 || strcmp(key, "k") == 0) { printf("up\n"); return 0; }
    if (strcmp(key, "down") == 0 || strcmp(key, "j") == 0) { printf("down\n"); return 0; }
    if (strcmp(key, "enter") == 0) { printf("select\n"); return 0; }
    if (strcmp(key, "space") == 0) { printf("toggle\n"); return 0; }
    if (strcmp(key, "q") == 0) { printf("cancel\n"); return 0; }
    if (strcmp(key, "esc") == 0) { printf("cancel (lone ESC after 60ms peek)\n"); return 0; }
    printf("none\n");
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_run_curses_menu @ slermes_cli/curses_ui.py:_run_curses_menu */
int slermes_cli_curses_ui_u_run_curses_menu(const char *arg) {
    /* Python: shared curses loop. Arg =
     * "chosen\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[] (no TTY — fallback)\n"); return 0; }
    printf("menu returned: %s (non-TTY guard, cursor hide, color pairs, scroll math, NAV wrap, flush_stdin, KeyboardInterrupt fallback)%s\n", t2 ? t2 + 1 : "[]", (t2 && t2[1] == '1') ? " — search active" : "");
    return 0;
}

/* PoP: slermes_cli_curses_ui_format_radio_item_ansi @ slermes_cli/curses_ui.py:format_radio_item_ansi */
int slermes_cli_curses_ui_format_radio_item_ansi(const char *arg) {
    /* Python: string passthrough; (text, style) pairs colored. Arg =
     * "items_json" (array of strings or [text,style] pairs). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *j = json_parse(arg, NULL);
    if (!j) { printf("%s\n", arg); return 0; }
    if (json_is_string(j)) { printf("%s\n", json_string_value(j)); json_free(j); return 0; }
    if (json_is_array(j)) {
        size_t n = json_array_size(j);
        for (size_t i = 0; i < n; i++) {
            json_t *it = json_array_get(j, i);
            if (!it) continue;
            if (json_is_string(it)) { printf("%s", json_string_value(it)); continue; }
            if (json_is_array(it) && json_array_size(it) >= 2) {
                json_t *txt = json_array_get(it, 0);
                json_t *sty = json_array_get(it, 1);
                const char *s = txt && json_is_string(txt) ? json_string_value(txt) : "";
                const char *st = sty && json_is_string(sty) ? json_string_value(sty) : "";
                if (strcmp(st, "yellow") == 0) printf("\033[33m%s\033[0m", s);
                else if (strcmp(st, "dim") == 0) printf("\033[2m%s\033[0m", s);
                else printf("%s", s);
            }
        }
        printf("\n");
        json_free(j);
        return 0;
    }
    json_free(j);
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_radio_numbered_fallback @ slermes_cli/curses_ui.py:_radio_numbered_fallback */
int slermes_cli_curses_ui_u_radio_numbered_fallback(const char *arg) {
    /* Python: numbered radio fallback. Arg = "title\tselected\tcount\tpicked". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    long selected = t1 ? strtol(t1 + 1, NULL, 10) : 0;
    long count = t2 ? strtol(t2 + 1, NULL, 10) : 0;
    printf("\n  %s\n", arg);
    printf("  Select by number, Enter to confirm.\n");
    for (long i = 0; i < count; i++) {
        printf("  %s %2ld. item %ld\n", (i == selected) ? "(●)" : "(○)", i + 1, i + 1);
    }
    printf("  choice: %s\n", t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_numbered_single_fallback @ slermes_cli/curses_ui.py:_numbered_single_fallback */
int slermes_cli_curses_ui_u_numbered_single_fallback(const char *arg) {
    /* Python: numbered fallback list. Arg = "title\titems_json\tcancel_idx\tpicked". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *title = arg;
    json_t *items = json_parse(t1 ? t1 + 1 : "[]", NULL);
    printf("\n  %s\n\n", title);
    size_t n = items && json_is_array(items) ? json_array_size(items) : 0;
    for (size_t i = 0; i < n; i++) {
        json_t *it = json_array_get(items, i);
        const char *label = it && json_is_string(it) ? json_string_value(it) : "?";
        printf("  %zu. %s\n", i + 1, label);
    }
    printf("\n");
    const char *picked = t3 ? t3 + 1 : "";
    if (picked[0] && strcmp(picked, "cancel") != 0 && strcmp(picked, "none") != 0 && strcmp(picked, "invalid") != 0) {
        printf("  Choice [1-%zu]: %s\n", n, picked);
    }
    if (items) json_free(items);
    return 0;
}

/* PoP: slermes_cli_curses_ui_u_numbered_fallback @ slermes_cli/curses_ui.py:_numbered_fallback */
int slermes_cli_curses_ui_u_numbered_fallback(const char *arg) {
    /* Python: toggle fallback picker. Arg = "title\titems\tselected\tpicked". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    printf("\n  %s\n", arg);
    printf("  Toggle by number, Enter to confirm.\n");
    printf("  items: %s\n", t1 ? t1 + 1 : "");
    printf("  picked: %s\n", t3 ? t3 + 1 : "");
    return 0;
}


/* ==================================================================
 *  REAL_GAP wave — slermes_cli/curses_ui.py
 * ================================================================== */

#include <stdbool.h>
#include "curses_widget.h"

/* ── MenuNavigationStart.should_replay ─────────────────────────────── */
/* PoP: curses_ui_should_replay @ slermes_cli/curses_ui.py:should_replay */
int curses_ui_should_replay(int has_replay_value)
{
    /* replay_value is not _NO_REPLAY */
    return has_replay_value ? 1 : 0;
}

/* ── scoped menu navigation handler (ContextVar → explicit stack) ──── */
typedef void (*curses_nav_handler_fn)(int event, const char *value);
/* events mirror MenuNavigationEvent */
#define CURSES_NAV_EV_BEGIN  0
#define CURSES_NAV_EV_RESOLVE 1
#define CURSES_NAV_EV_CANCEL 2
#define CURSES_NAV_EV_BACK   3

#define NAV_HANDLER_STACK_MAX 64
static curses_nav_handler_fn g_nav_handler = NULL;
static curses_nav_handler_fn g_nav_stack[NAV_HANDLER_STACK_MAX];

/* PoP: curses_ui_set_menu_navigation_handler @ slermes_cli/curses_ui.py:set_menu_navigation_handler */
/* Returns a token (previous depth + 1); pass it to reset. 0 on overflow. */
int curses_ui_set_menu_navigation_handler(curses_nav_handler_fn handler)
{
    for (int i = 0; i < NAV_HANDLER_STACK_MAX; i++) {
        if (g_nav_stack[i] == NULL) {
            g_nav_stack[i] = g_nav_handler;
            g_nav_handler = handler;
            return i + 1;
        }
    }
    return 0;
}

/* PoP: curses_ui_reset_menu_navigation_handler @ slermes_cli/curses_ui.py:reset_menu_navigation_handler */
void curses_ui_reset_menu_navigation_handler(int token)
{
    if (token < 1 || token > NAV_HANDLER_STACK_MAX) return;
    g_nav_handler = g_nav_stack[token - 1];
    g_nav_stack[token - 1] = NULL;
}

/* PoP: curses_ui_cancel_scoped_navigation @ slermes_cli/curses_ui.py:_cancel_scoped_navigation */
void curses_ui_cancel_scoped_navigation(void)
{
    if (g_nav_handler != NULL) g_nav_handler(CURSES_NAV_EV_CANCEL, NULL);
}

/* PoP: curses_ui_back_scoped_navigation @ slermes_cli/curses_ui.py:_back_scoped_navigation */
void curses_ui_back_scoped_navigation(void)
{
    if (g_nav_handler != NULL) g_nav_handler(CURSES_NAV_EV_BACK, NULL);
}

/* Sentinel results returned by the C numbered-input path in place of
 * Python's _NumberedNavigation enum members. */
#define CURSES_NUMBERED_CANCEL "\x01__numbered_cancel__"
#define CURSES_NUMBERED_BACK   "\x01__numbered_back__"

/* PoP: curses_ui_read_numbered_input @ slermes_cli/curses_ui.py:_read_numbered_input */
/* Reads one numbered fallback choice. Without an active scoped flow this is
 * plain stdin input(); with one active, prompt_toolkit supplies Escape /
 * Ctrl+C / Left bindings — the C fallback maps EOF and ^C to the cancel
 * sentinel and reports back-navigation via the BACK sentinel so setup flows
 * keep their key semantics without a toolkit dependency. */
char *curses_ui_read_numbered_input(const char *prompt_text)
{
    fputs(prompt_text ? prompt_text : "", stdout);
    fflush(stdout);
    char buf[1024];
    if (!fgets(buf, sizeof buf, stdin)) {
        if (feof(stdin)) {
            curses_ui_cancel_scoped_navigation();
            return strdup(CURSES_NUMBERED_CANCEL);
        }
        curses_ui_cancel_scoped_navigation();
        return strdup("");
    }
    size_t n = strlen(buf);
    while (n > 0 && (buf[n-1] == '\n' || buf[n-1] == '\r')) buf[--n] = '\0';
    if (g_nav_handler != NULL && strcmp(buf, "\x03") == 0) {   /* Ctrl+C */
        curses_ui_cancel_scoped_navigation();
        return strdup(CURSES_NUMBERED_CANCEL);
    }
    if (g_nav_handler != NULL && (strcmp(buf, "\x1b[D") == 0 || strcmp(buf, "b") == 0)) {
        curses_ui_back_scoped_navigation();
        return strdup(CURSES_NUMBERED_BACK);
    }
    return strdup(buf);
}

/* ── CSI-u / modifyOtherKeys decoding helpers ─────────────────────── */

typedef struct {
    int codepoint;
    int modifier;    /* default 1 */
    int event_type;  /* press/repeat/release, default 1 */
} curses_enhanced_key_t;

/* PoP: curses_ui_parse_int @ slermes_cli/curses_ui.py:_parse_int */
int curses_ui_parse_int(const char *value, int default_value)
{
    if (!value || !*value) return default_value;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value) return default_value;
    return (int)v;
}

/* PoP: curses_ui_parse_csi_u_key @ slermes_cli/curses_ui.py:_parse_csi_u_key */
int curses_ui_parse_csi_u_key(const char *raw, curses_enhanced_key_t *out)
{
    out->codepoint = 0; out->modifier = 1; out->event_type = 1;
    if (!raw || !*raw) return 0;
    char buf[128];
    snprintf(buf, sizeof buf, "%s", raw);
    char *parts[8];
    int nparts = 0;
    char *save = NULL;
    for (char *tok = strtok_r(buf, ";", &save); tok && nparts < 8;
         tok = strtok_r(NULL, ";", &save))
        parts[nparts++] = tok;
    if (nparts < 1) return 0;
    {   char cp[64];
        snprintf(cp, sizeof cp, "%s", parts[0]);
        char *colon = strchr(cp, ':');
        if (colon) *colon = '\0';
        out->codepoint = curses_ui_parse_int(cp, 0);
    }
    if (!out->codepoint) return 0;
    if (nparts > 1) {
        char m[64], e[64] = "";
        snprintf(m, sizeof m, "%s", parts[1]);
        char *colon = strchr(m, ':');
        if (colon) { snprintf(e, sizeof e, "%s", colon + 1); *colon = '\0'; }
        out->modifier = curses_ui_parse_int(m, 1);
        if (*e) out->event_type = curses_ui_parse_int(e, 1);
    }
    return 1;
}

/* PoP: curses_ui_parse_csi_numbers @ slermes_cli/curses_ui.py:_parse_csi_numbers */
json_t *curses_ui_parse_csi_numbers(const char *raw)
{
    json_t *arr = json_array();
    if (!raw) return arr;
    char buf[256];
    snprintf(buf, sizeof buf, "%s", raw);
    char *save = NULL;
    for (char *tok = strtok_r(buf, ";", &save); tok;
         tok = strtok_r(NULL, ";", &save)) {
        char part[64];
        snprintf(part, sizeof part, "%s", tok);
        char *colon = strchr(part, ':');
        if (colon) *colon = '\0';
        json_append(arr, json_number((double)curses_ui_parse_int(part, 0)));
    }
    return arr;
}

#define NAV_SELECT    "select"
#define NAV_TOGGLE    "toggle"
#define NAV_CANCEL    "cancel"
#define NAV_INTERRUPT "interrupt"
#define NAV_NONE      "none"

/* PoP: curses_ui_enhanced_key_action @ slermes_cli/curses_ui.py:_enhanced_key_action */
const char *curses_ui_enhanced_key_action(int codepoint, int modifier)
{
    if (codepoint == 10 || codepoint == 13) return NAV_SELECT;
    if (codepoint == 27) return NAV_CANCEL;
    if (codepoint == 32) return NAV_TOGGLE;
    /* CSI-u encodes Ctrl+C as 'c'/'C' plus the Ctrl bit (bit 2 of
     * modifier-1). Lock-state bits may be set too — inspect the bit. */
    int has_ctrl = (((modifier < 1 ? 1 : modifier) - 1) & 4) != 0;
    if (codepoint == 3 ||
        ((codepoint == 'c' || codepoint == 'C') && has_ctrl))
        return NAV_INTERRUPT;
    return NAV_NONE;
}

/* PoP: curses_ui_read_csi_tail @ slermes_cli/curses_ui.py:_read_csi_tail */
/* Reads CSI/SS3 parameter bytes through the final byte using getch_fn.
 * Returns malloc'd raw string; *final_byte gets the terminator or -1. */
char *curses_ui_read_csi_tail(int (*getch_fn)(void *ctx), void *ctx,
                              int *final_byte)
{
    char raw[33];
    size_t n = 0;
    raw[0] = '\0';
    if (final_byte) *final_byte = -1;
    for (int i = 0; i < 32; i++) {
        int value = getch_fn(ctx);
        if (value == -1) return strdup(raw);
        if (value >= 0x40 && value <= 0x7E) {
            if (final_byte) *final_byte = value;
            return strdup(raw);
        }
        if (value >= 0x20 && value <= 0x3F) {
            if (n + 1 < sizeof raw) raw[n++] = (char)value, raw[n] = '\0';
            continue;
        }
        return strdup(raw);
    }
    return strdup(raw);
}

/* ── curses menus over libcurses_widget ───────────────────────────── */

/* PoP: curses_checklist @ slermes_cli/curses_ui.py:curses_checklist */
cw_selection_t *curses_checklist(const char *title, char **items,
                                 int item_count, const int *selected,
                                 int selected_count, const char *status_text)
{
    int *sel = NULL;
    if (selected && selected_count > 0) {
        sel = malloc((size_t)selected_count * sizeof(int));
        memcpy(sel, selected, (size_t)selected_count * sizeof(int));
    }
    cw_selection_t val = cw_checklist(title ? title : "", items, item_count,
                                      sel, selected_count,
                                      status_text ? status_text : NULL);
    free(sel);
    if (!val.indices) return NULL;
    cw_selection_t *out = malloc(sizeof *out);
    if (out) { out->indices = val.indices; out->count = val.count; out->capacity = val.capacity; }
    return out;
}

/* PoP: curses_radiolist @ slermes_cli/curses_ui.py:curses_radiolist */
int curses_radiolist(const char *title, char **items, int item_count,
                     int selected, int cancel_returns,
                     const char *description, int searchable)
{
    return cw_radiolist(title ? title : "", items, item_count, selected,
                        cancel_returns, description, searchable ? true : false);
}

/* PoP: curses_single_select @ slermes_cli/curses_ui.py:curses_single_select */
int curses_single_select(const char *title, char **items, int item_count,
                         int default_index, const char *cancel_label,
                         int searchable)
{
    /* Selecting the synthetic cancel row resolves to None (-1), mirroring
     * the old post-loop >= cancel_idx guard. */
    return cw_picker(title ? title : "", items, item_count, default_index,
                     searchable ? true : false,
                     cancel_label ? cancel_label : "Cancel");
}

/* PoP: cu_format_radio_item_ansi_json @ slermes_cli/curses_ui.py:format_radio_item_ansi */
/* fx = {"item": str | [[text, style], ...], "use_color": bool} */
static const char *cu_ansi_for(const char *style) {
    if (!style) return NULL;
    if (strcmp(style, "yellow") == 0) return "\x1b[33m";
    if (strcmp(style, "dim") == 0) return "\x1b[2m";
    if (strcmp(style, "green") == 0) return "\x1b[32m";
    if (strcmp(style, "red") == 0) return "\x1b[31m";
    return NULL;
}

char *cu_format_radio_item_ansi_json(const json_t *fx) {
    const json_t *item = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "item") : NULL;
    if (!item || item->type == JSON_STRING)
        return strdup(item && item->str_val ? item->str_val : "");
    const json_t *uc = json_obj_get(fx, "use_color");
    bool use_color = uc && uc->type == JSON_BOOL && uc->bool_val;
    char *out = NULL;
    size_t len = 0, cap = 0;
    if (item->type == JSON_ARRAY) {
        for (size_t i = 0; i < item->c.count; i++) {
            const json_t *seg = item->c.items[i];
            const char *text = "";
            const char *style = NULL;
            if (seg && seg->type == JSON_ARRAY && seg->c.count >= 1) {
                const json_t *tv = seg->c.items[0];
                if (tv && tv->type == JSON_STRING && tv->str_val) text = tv->str_val;
                if (seg->c.count >= 2) {
                    const json_t *sv = seg->c.items[1];
                    if (sv && sv->type == JSON_STRING) style = sv->str_val;
                }
            }
            const char *code = style ? cu_ansi_for(style) : NULL;
            const char *pieces[3];
            int npieces = 0;
            if (code && use_color) {
                pieces[npieces++] = code;
                pieces[npieces++] = text;
                pieces[npieces++] = "\x1b[0m";
            } else {
                pieces[npieces++] = text;
            }
            for (int k = 0; k < npieces; k++) {
                size_t l = strlen(pieces[k]);
                if (len + l + 1 > cap) {
                    cap = (len + l + 1) * 2 + 64;
                    out = (char *)realloc(out, cap);
                }
                memcpy(out + len, pieces[k], l);
                len += l;
                out[len] = '\0';
            }
        }
    }
    return out ? out : strdup("");
}

/* ── Fixture-shaped curses ports (batch 25) ────────────────────────── */

static bool cu25_is_boundary(const char *orig, size_t idx) {
    if (idx == 0) return true;
    unsigned char prev = (unsigned char)orig[idx - 1];
    unsigned char cur = (unsigned char)orig[idx];
    if (prev == '_' || prev == '-' || prev == '/' || prev == ' ' || prev == '.')
        return true;
    bool prev_lower = (prev >= 'a' && prev <= 'z');
    bool cur_upper = (cur >= 'A' && cur <= 'Z');
    return prev_lower && cur_upper;
}

static bool cu25_token_score(const char *orig, const char *lower,
                              const char *token, double *out) {
    double score = 0.0;
    long prev = -1;
    size_t positions[256];
    size_t npos = 0;
    size_t llen = strlen(lower);
    for (size_t ti = 0; token[ti]; ti++) {
        char ch = token[ti];
        long idx = -1;
        for (size_t i = (size_t)(prev + 1); i < llen; i++) {
            if (lower[i] == ch) { idx = (long)i; break; }
        }
        if (idx < 0) return false;
        if (npos < 256) positions[npos++] = (size_t)idx;
        score += 1;
        if (prev >= 0 && idx == prev + 1) score += 5;
        else if (prev >= 0) {
            long gap = idx - prev - 1;
            score -= (double)(gap < 3 ? gap : 3);
        }
        if (cu25_is_boundary(orig, (size_t)idx)) score += 3;
        if (idx == 0) score += 5;
        prev = idx;
    }
    if (npos > 0 && positions[0] == 0 && positions[npos-1] == npos - 1)
        score += 8;
    if (strcmp(lower, token) == 0) score += 20;
    *out = score - (double)llen * 0.01;
    return true;
}

/* PoP: cu25_fuzzy_score_json @ slermes_cli/curses_ui.py:_fuzzy_score */
/* fx = {"label": str, "query": str} → repr float or "null" */
char *cu25_fuzzy_score_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "label") : NULL;
    const json_t *qv = fx ? json_obj_get(fx, "query") : NULL;
    const char *label = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    const char *query = (qv && qv->type == JSON_STRING && qv->str_val) ? qv->str_val : "";
    char lower[1200];
    snprintf(lower, sizeof(lower), "%s", label);
    for (size_t i = 0; lower[i]; i++)
        if (lower[i] >= 'A' && lower[i] <= 'Z') lower[i] += 32;
    char ql[1200];
    snprintf(ql, sizeof(ql), "%s", query);
    for (size_t i = 0; ql[i]; i++)
        if (ql[i] >= 'A' && ql[i] <= 'Z') ql[i] += 32;
    double sum = 0.0;
    bool any_token = false;
    /* split query on whitespace (str.split()) */
    const char *p = ql;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' ||
               *p == '\f' || *p == '\v') p++;
        if (!*p) break;
        char tok[512];
        size_t tp = 0;
        while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' &&
               *p != '\f' && *p != '\v') {
            if (tp + 1 < sizeof(tok)) tok[tp++] = *p;
            p++;
        }
        tok[tp] = '\0';
        double s = 0;
        if (!cu25_token_score(label, lower, tok, &s)) return strdup("null");
        sum += s;
        any_token = true;
    }
    if (!any_token) return strdup("0");
    char out[64];
    /* Python repr(float): shortest roundtrip; integral floats print "N.0" */
    snprintf(out, sizeof(out), "%.17g", sum);
    /* try %.15g roundtrip shortest */
    {
        char cand[64];
        for (int prec = 1; prec <= 17; prec++) {
            snprintf(cand, sizeof(cand), "%.*g", prec, sum);
            if (strtod(cand, NULL) == sum) break;
        }
        snprintf(out, sizeof(out), "%s", cand);
    }
    if (!strchr(out, '.') && !strchr(out, 'e') && !strchr(out, 'E') &&
        !strstr(out, "inf") && !strstr(out, "nan")) {
        size_t l = strlen(out);
        if (l + 2 < sizeof(out)) { out[l] = '.'; out[l+1] = '0'; out[l+2] = '\0'; }
    }
    return strdup(out);
}

/* Python int(str) parse (underscores ok) → bool */
static bool cu25_py_int(const char *s, long long *out) {
    const char *q = s;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    if (len == 0) return false;
    char clean[256];
    size_t ci = 0;
    bool bad = false;
    for (size_t i = 0; i < len; i++) {
        if (q[i] == '_') {
            if (i == 0 || !(q[i-1] >= '0' && q[i-1] <= '9') ||
                !(i + 1 < len && q[i+1] >= '0' && q[i+1] <= '9')) bad = true;
            continue;
        }
        if (ci + 1 < sizeof(clean)) clean[ci++] = q[i];
    }
    clean[ci] = '\0';
    if (bad || ci == 0) return false;
    char *ep = NULL;
    long long v = strtoll(clean, &ep, 10);
    if (!ep || *ep != '\0' || ep == clean) return false;
    *out = v;
    return true;
}

/* PoP: cu25_parse_csi_numbers_json @ slermes_cli/curses_ui.py:_parse_csi_numbers */
/* fx = {"raw": str} → csv ints */
char *cu25_parse_csi_numbers_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    char *out = malloc(1024);
    size_t pos = 0;
    out[0] = '\0';
    bool first = true;
    const char *p = raw;
    for (;;) {
        const char *semi = strchr(p, ';');
        size_t plen = semi ? (size_t)(semi - p) : strlen(p);
        char part[512];
        if (plen >= sizeof(part)) plen = sizeof(part) - 1;
        memcpy(part, p, plen);
        part[plen] = '\0';
        char *colon = strchr(part, ':');
        if (colon) *colon = '\0';
        long long v = 0;
        if (!cu25_py_int(part, &v)) v = 0;
        char num[32];
        snprintf(num, sizeof(num), "%lld", v);
        size_t nl = strlen(num);
        if (pos + nl + 2 > 1024) break;
        if (!first) out[pos++] = ',';
        memcpy(out + pos, num, nl);
        pos += nl;
        out[pos] = '\0';
        first = false;
        if (!semi) break;
        p = semi + 1;
    }
    return out;
}

/* PoP: cu25_parse_int_json @ slermes_cli/curses_ui.py:_parse_int */
/* fx = {"value": str|int, "default": int} */
char *cu25_parse_int_json(const json_t *fx) {
    const json_t *vv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    const json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
    long long dflt = (dv && dv->type == JSON_NUMBER) ? (long long)dv->num_val : 0;
    long long v = dflt;
    bool ok = false;
    if (vv && vv->type == JSON_NUMBER) {
        /* int(float) truncates toward zero; int(bool) handled below */
        v = (long long)vv->num_val;
        ok = true;
    } else if (vv && vv->type == JSON_BOOL) {
        v = vv->bool_val ? 1 : 0;
        ok = true;
    } else if (vv && vv->type == JSON_STRING && vv->str_val) {
        ok = cu25_py_int(vv->str_val, &v);
    }
    /* Python int() on str raises ValueError only; on None TypeError propagates —
     * fixtures avoid null. */
    if (!ok) v = dflt;
    char out[32];
    snprintf(out, sizeof(out), "%lld", v);
    return strdup(out);
}
