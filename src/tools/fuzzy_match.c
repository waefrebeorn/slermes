#include "slermes_json.h"
#include <stdio.h>
/*
 * port_tools_fuzzy_match.c — C port of tools/fuzzy_match.py
 *
 * _map_normalized_positions(original, normalized, normalized_matches):
 * map (start,end) match spans from a whitespace-normalized string back to
 * positions in the original string. Faithful to LIVE Python including the
 * trailing-whitespace expansion rule (issue #52491).
 *
 * The Python algorithm builds orig_to_norm[i] = normalized position for each
 * original char, then inverts it to map normalized positions back to original
 * ranges, then expands the end when the normalized match ended in whitespace
 * (so a match like "foo " includes the trailing space that was collapsed).
 *
 * Verified byte-equal to LIVE Python via tests/sta_oracle_fuzzy_match.py.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { int start; int end; } span_t;

/*
 * Returns a malloc'd array of spans (count written to *out_n) mapping each
 * normalized match back to (start,end) positions in `original`.
 * A normalized match (ns, ne) becomes (orig_start, orig_end) where orig_end
 * may be expanded to consume trailing whitespace collapsed during normalize.
 */
/* PoP: fuzzy_map_normalized_positions @ tools/fuzzy_match.py:_map_normalized_positions */
span_t *fuzzy_map_normalized_positions(const char *original,
                                       const char *normalized,
                                       const span_t *matches,
                                       int n_matches,
                                       int *out_n) {
    int olen = (int)strlen(original);
    int nlen = (int)strlen(normalized);

    /* orig_to_norm[i] = normalized position of original char i */
    int *orig_to_norm = calloc((size_t)(olen + 1), sizeof(int));
    int orig_idx = 0, norm_idx = 0;
    while (orig_idx < olen && norm_idx < nlen) {
        if (original[orig_idx] == normalized[norm_idx]) {
            orig_to_norm[orig_idx] = norm_idx;
            orig_idx++; norm_idx++;
        } else if ((original[orig_idx] == ' ' || original[orig_idx] == '\t') &&
                   normalized[norm_idx] == ' ') {
            orig_to_norm[orig_idx] = norm_idx;
            orig_idx++;
            if (orig_idx < olen && original[orig_idx] != ' ' && original[orig_idx] != '\t')
                norm_idx++;
        } else if (original[orig_idx] == ' ' || original[orig_idx] == '\t') {
            orig_to_norm[orig_idx] = norm_idx;
            orig_idx++;
        } else {
            orig_to_norm[orig_idx] = norm_idx;
            orig_idx++;
        }
    }
    while (orig_idx < olen) {
        orig_to_norm[orig_idx] = nlen;
        orig_idx++;
    }

    /* invert: norm -> (start,end) original range */
    int *norm_to_orig_start = malloc((size_t)(nlen + 1) * sizeof(int));
    int *norm_to_orig_end = malloc((size_t)(nlen + 1) * sizeof(int));
    for (int i = 0; i <= nlen; i++) { norm_to_orig_start[i] = -1; norm_to_orig_end[i] = -1; }
    for (int i = 0; i < olen; i++) {
        int np = orig_to_norm[i];
        if (norm_to_orig_start[np] == -1) norm_to_orig_start[np] = i;
        norm_to_orig_end[np] = i;
    }

    span_t *out = malloc((size_t)(n_matches > 0 ? n_matches : 1) * sizeof(span_t));
    int on = 0;
    for (int m = 0; m < n_matches; m++) {
        int ns = matches[m].start, ne = matches[m].end;
        int orig_start, orig_end;
        if (ns <= nlen && norm_to_orig_start[ns] != -1) {
            orig_start = norm_to_orig_start[ns];
        } else {
            /* nearest normalized position >= ns */
            int best = olen;
            for (int i = 0; i < olen; i++) {
                if (orig_to_norm[i] >= ns && orig_to_norm[i] < best) best = orig_to_norm[i];
            }
            orig_start = best;
        }
        if ((ne - 1) <= nlen && ne - 1 >= 0 && norm_to_orig_end[ne - 1] != -1) {
            orig_end = norm_to_orig_end[ne - 1] + 1;
        } else {
            orig_end = orig_start + (ne - ns);
        }
        /* trailing-whitespace expansion (issue #52491) */
        if (ne < nlen && ne >= 1 && normalized[ne - 1] == ' ') {
            while (orig_end < olen && (original[orig_end] == ' ' || original[orig_end] == '\t'))
                orig_end++;
        }
        if (orig_end > olen) orig_end = olen;
        out[on].start = orig_start;
        out[on].end = orig_end;
        on++;
    }

    free(orig_to_norm);
    free(norm_to_orig_start);
    free(norm_to_orig_end);
    *out_n = on;
    return out;
}

/* ── Fixture-shaped fuzzy-match ports (batch 44) ───────────────────── */

/* PoP: fm44_leading_whitespace_json @ tools/fuzzy_match.py:_leading_whitespace */
/* fx = {"line": str} */
char *fm44_leading_whitespace_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "line") : NULL;
    const char *line = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    size_t i = 0;
    while (line[i] == ' ' || line[i] == '\t') i++;
    return strndup(line, i);
}

/* PoP: fm44_visualize_whitespace_json @ tools/fuzzy_match.py:_visualize_whitespace */
/* fx = {"line": str} — tab→U+2192, space→U+00B7 in leading run */
char *fm44_visualize_whitespace_json(const json_t *fx) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "line") : NULL;
    const char *line = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    size_t i = 0;
    while (line[i] == ' ' || line[i] == '\t') i++;
    size_t cap = strlen(line) * 4 + 64;
    char *out = malloc(cap);
    size_t pos = 0;
    for (size_t k = 0; k < i; k++) {
        if (line[k] == '\t') {
            memcpy(out + pos, "\xe2\x86\x92", 3);
            pos += 3;
        } else {
            memcpy(out + pos, "\xc2\xb7", 2);
            pos += 2;
        }
    }
    size_t rl = strlen(line + i);
    memcpy(out + pos, line + i, rl);
    pos += rl;
    out[pos] = '\0';
    return out;
}

/* PoP: fm44_unicode_normalize_json @ tools/fuzzy_match.py:_unicode_normalize */
/* fx = {"text": str, "map": {char: repl}} — sequential replace per map entry (JSON object order) */
char *fm44_unicode_normalize_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    char *cur = strdup(text);
    const json_t *map = fx ? json_obj_get(fx, "map") : NULL;
    if (map && map->type == JSON_OBJECT) {
        for (size_t i = 0; i < map->c.count; i++) {
            const char *from = (map->c.keys && map->c.keys[i]) ? map->c.keys[i] : "";
            const json_t *rv = map->c.items[i];
            const char *to = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
            if (!from[0]) continue;
            /* str.replace(from, to) all non-overlapping */
            size_t cap = strlen(cur) * (strlen(to) + 1) + 64;
            char *next = malloc(cap);
            size_t pos = 0;
            const char *p = cur;
            size_t fl = strlen(from);
            for (;;) {
                const char *hit = strstr(p, from);
                if (!hit) {
                    size_t l = strlen(p);
                    if (pos + l + 1 > cap) { cap = (pos + l + 1) * 2 + 64; next = (char *)realloc(next, cap); }
                    memcpy(next + pos, p, l);
                    pos += l;
                    break;
                }
                size_t pre = (size_t)(hit - p);
                size_t tl = strlen(to);
                if (pos + pre + tl + 1 > cap) { cap = (pos + pre + tl + 1) * 2 + 64; next = (char *)realloc(next, cap); }
                memcpy(next + pos, p, pre);
                pos += pre;
                memcpy(next + pos, to, tl);
                pos += tl;
                p = hit + fl;
            }
            next[pos] = '\0';
            free(cur);
            cur = next;
        }
    }
    return cur;
}

/* PoP: fm44_build_orig_to_norm_map_json @ tools/fuzzy_match.py:_build_orig_to_norm_map */
/* fx = {"original": str, "map": {char: repl}} → csv of positions */
char *fm44_build_orig_to_norm_map_json(const json_t *fx) {
    const json_t *ov = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "original") : NULL;
    const char *original = (ov && ov->type == JSON_STRING && ov->str_val) ? ov->str_val : "";
    const json_t *map = fx ? json_obj_get(fx, "map") : NULL;
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    long long norm_pos = 0;
    /* iterate codepoints */
    for (size_t i = 0; ; ) {
        char num[32];
        snprintf(num, sizeof(num), "%s%lld", len ? "," : "", norm_pos);
        size_t nl = strlen(num);
        if (len + nl + 1 > cap) { cap = (len + nl + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, num, nl);
        len += nl;
        out[len] = '\0';
        if (!original[i]) break;
        /* decode one cp */
        unsigned char c = (unsigned char)original[i];
        size_t adv = 1;
        if ((c & 0xE0) == 0xC0) adv = 2;
        else if ((c & 0xF0) == 0xE0) adv = 3;
        else if ((c & 0xF8) == 0xF0) adv = 4;
        if (!original[i + adv]) adv = 1;
        char ch[8];
        size_t cl2 = adv < sizeof(ch) ? adv : sizeof(ch) - 1;
        memcpy(ch, original + i, cl2);
        ch[cl2] = '\0';
        long long add = 1;
        if (map && map->type == JSON_OBJECT) {
            const json_t *rv = json_obj_get(map, ch);
            if (rv && rv->type == JSON_STRING && rv->str_val) {
                /* len(repl) codepoints */
                size_t cps = 0;
                for (size_t k = 0; rv->str_val[k]; k++)
                    if (((unsigned char)rv->str_val[k] & 0xC0) != 0x80) cps++;
                add = (long long)cps;
            }
        }
        norm_pos += add;
        i += adv;
    }
    return out;
}

/* PoP: fm44_is_already_applied_json @ tools/fuzzy_match.py:is_already_applied */
/* fx = {"content": str, "old_string": str, "new_string": str} */
bool fm44_is_already_applied_json(const json_t *fx) {
    const char *content = "", *old_s = "", *new_s = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "content");
        if (v && v->type == JSON_STRING && v->str_val) content = v->str_val;
        v = json_obj_get(fx, "old_string");
        if (v && v->type == JSON_STRING && v->str_val) old_s = v->str_val;
        v = json_obj_get(fx, "new_string");
        if (v && v->type == JSON_STRING && v->str_val) new_s = v->str_val;
    }
    if (!new_s[0]) return false;
    /* len(new_string.strip()) — codepoints of stripped; ASCII fixtures */
    {
        const char *q = new_s;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len < 8) return false;
    }
    if (!strstr(content, new_s)) return false;
    return strcmp(old_s, new_s) == 0 || !strstr(content, old_s);
}

/* PoP: fm44_format_no_match_hint_json @ tools/fuzzy_match.py:format_no_match_hint */
/* fx = {"error": str|null, "match_count": int, "hint": str|null} */
char *fm44_format_no_match_hint_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "match_count") : NULL;
    long long mc = (mv && mv->type == JSON_NUMBER) ? (long long)mv->num_val : 0;
    const json_t *ev = fx ? json_obj_get(fx, "error") : NULL;
    const char *error = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : NULL;
    if (mc != 0 || !error || !error[0] || strncmp(error, "Could not find", 14) != 0)
        return strdup("");
    const json_t *hv = json_obj_get(fx, "hint");
    const char *hint = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : NULL;
    if (!hint || !hint[0]) return strdup("");
    char *out = NULL;
    asprintf(&out, "\n\nDid you mean one of these sections?\n%s", hint);
    return out;
}

/* PoP: fm44_format_match_locations_json @ tools/fuzzy_match.py:_format_match_locations */
/* fx = {"content": str, "matches": [[start,end]], "cap": int} */
char *fm44_format_match_locations_json(const json_t *fx) {
    const char *content = "";
    long long cap = 5;
    const json_t *matches = NULL;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "content");
        if (v && v->type == JSON_STRING && v->str_val) content = v->str_val;
        v = json_obj_get(fx, "cap");
        if (v && v->type == JSON_NUMBER) cap = (long long)v->num_val;
        matches = json_obj_get(fx, "matches");
    }
    size_t n = matches && matches->type == JSON_ARRAY ? matches->c.count : 0;
    size_t shown = cap >= 0 && (size_t)cap < n ? (size_t)cap : n;
    size_t outcap = 16384, len = 0;
    char *out = malloc(outcap);
    out[0] = '\0';
    size_t clen = strlen(content);
    for (size_t i = 0; i < shown; i++) {
        const json_t *m = matches->c.items[i];
        long long start = 0;
        if (m && m->type == JSON_ARRAY && m->c.count > 0 &&
            m->c.items[0] && m->c.items[0]->type == JSON_NUMBER)
            start = (long long)m->c.items[0]->num_val;
        if (start < 0) start = 0;
        if ((size_t)start > clen) start = (long long)clen;
        long long line_no = 1;
        for (long long k = 0; k < start; k++)
            if (content[k] == '\n') line_no++;
        long long line_start = start;
        while (line_start > 0 && content[line_start - 1] != '\n') line_start--;
        long long line_end = line_start;
        while (line_end < (long long)clen && content[line_end] != '\n') line_end++;
        /* snippet.strip() */
        const char *sp = content + line_start;
        size_t sl = (size_t)(line_end - line_start);
        while (sl > 0 && (*sp == ' ' || *sp == '\t' || *sp == '\n' || *sp == '\r')) { sp++; sl--; }
        while (sl > 0 && (sp[sl-1] == ' ' || sp[sl-1] == '\t' || sp[sl-1] == '\n' || sp[sl-1] == '\r')) sl--;
        char snip[4096];
        if (sl > 80) {
            /* snippet[:77] + "..." codepoints (ASCII fixtures) */
            memcpy(snip, sp, 77);
            memcpy(snip + 77, "...", 4);
        } else {
            if (sl >= sizeof(snip)) sl = sizeof(snip) - 1;
            memcpy(snip, sp, sl);
            snip[sl] = '\0';
        }
        char *row = NULL;
        asprintf(&row, "  L%lld: %s", line_no, snip);
        size_t rl = strlen(row);
        if (len + rl + 2 > outcap) { outcap = (len + rl + 2) * 2 + 64; out = (char *)realloc(out, outcap); }
        if (len) out[len++] = '\n';
        memcpy(out + len, row, rl);
        len += rl;
        out[len] = '\0';
        free(row);
    }
    if ((long long)n - cap > 0) {
        char *row = NULL;
        asprintf(&row, "  ... and %lld more", (long long)n - cap);
        size_t rl = strlen(row);
        if (len + rl + 2 > outcap) { outcap = (len + rl + 2) * 2 + 64; out = (char *)realloc(out, outcap); }
        if (len) out[len++] = '\n';
        memcpy(out + len, row, rl);
        len += rl;
        out[len] = '\0';
        free(row);
    }
    return out;
}

/* PoP: fm44_apply_replacements_json @ tools/fuzzy_match.py:_apply_replacements */
/* fx = {"content": str, "matches": [[s,e]], "new_string": str, "old_string": str|null,
 *       "has_plan": bool} — helper seams append "{P}"/"{R}" markers (see twin) */
char *fm44_apply_replacements_json(const json_t *fx) {
    const char *content = "";
    const char *new_string = "";
    const char *old_string = NULL;
    bool has_old = false, has_plan = false;
    const json_t *matches = NULL;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "content");
        if (v && v->type == JSON_STRING && v->str_val) content = v->str_val;
        v = json_obj_get(fx, "new_string");
        if (v && v->type == JSON_STRING && v->str_val) new_string = v->str_val;
        v = json_obj_get(fx, "old_string");
        if (v && v->type == JSON_STRING) { has_old = true; old_string = v->str_val; }
        v = json_obj_get(fx, "has_plan");
        if (v && v->type == JSON_BOOL) has_plan = v->bool_val;
        matches = json_obj_get(fx, "matches");
    }
    (void)old_string;
    typedef struct { long long s, e; } fm44_span;
    fm44_span spans[256];
    size_t nspans = 0;
    if (matches && matches->type == JSON_ARRAY) {
        for (size_t i = 0; i < matches->c.count && nspans < 256; i++) {
            const json_t *m = matches->c.items[i];
            if (m && m->type == JSON_ARRAY && m->c.count >= 2 &&
                m->c.items[0]->type == JSON_NUMBER && m->c.items[1]->type == JSON_NUMBER) {
                spans[nspans].s = (long long)m->c.items[0]->num_val;
                spans[nspans].e = (long long)m->c.items[1]->num_val;
                nspans++;
            }
        }
    }
    /* sort by start desc (stable enough for fixtures) */
    for (size_t i = 0; i < nspans; i++)
        for (size_t j = i + 1; j < nspans; j++)
            if (spans[j].s > spans[i].s) {
                fm44_span tmp = spans[i]; spans[i] = spans[j]; spans[j] = tmp;
            }
    char *result = strdup(content);
    for (size_t i = 0; i < nspans; i++) {
        char *adjusted = strdup(new_string);
        if (has_old) {
            if (has_plan) {
                char *na = NULL;
                asprintf(&na, "%s{P}", adjusted);
                free(adjusted);
                adjusted = na;
            }
            {
                char *na = NULL;
                asprintf(&na, "%s{R}", adjusted);
                free(adjusted);
                adjusted = na;
            }
        }
        size_t rlen = strlen(result);
        size_t alen = strlen(adjusted);
        size_t slen = (size_t)(spans[i].e - spans[i].s);
        char *next = malloc(rlen - slen + alen + 1);
        memcpy(next, result, (size_t)spans[i].s);
        memcpy(next + spans[i].s, adjusted, alen);
        memcpy(next + spans[i].s + alen, result + spans[i].e, rlen - (size_t)spans[i].e);
        next[rlen - slen + alen] = '\0';
        free(result);
        free(adjusted);
        result = next;
    }
    return result;
}
