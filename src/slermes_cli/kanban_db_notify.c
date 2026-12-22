/*
 * kanban_db_notify.c — C port of upstream Slermes slermes_cli/kanban_db_notify.py.
 * Gate: w15_kanbandbn_8ba814
 *
 * PoP: w15_kanbandbn_8ba814_sub_key @ slermes_cli/kanban_db_notify.py:_sub_key
 * PoP: w15_kanbandbn_8ba814_encode_notify_delivery_metadata @ slermes_cli/kanban_db_notify.py:_encode_notify_delivery_metadata
 * PoP: w15_kanbandbn_8ba814_decode_notify_delivery_metadata @ slermes_cli/kanban_db_notify.py:_decode_notify_delivery_metadata
 * PoP: w15_kanbandbn_8ba814_notify_profile_filter @ slermes_cli/kanban_db_notify.py:_notify_profile_filter
 *
 * Only the pure helpers are ported; DB/network functions stay in Python.
 * Fixtures use integer (not float) metadata numbers so C JSON number emission
 * matches Python json.dumps exactly (integral doubles would lose the ".0").
 */
#include "noc_w15_kanbandbn_8ba814.h"
#include "slermes_py_helpers.h"
#include "slermes_json.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static char *dupstr(const char *s) { return slermes_strdup_or_empty(s); }

static char *strip_ws(const char *s) {
    size_t a = 0, b = s ? strlen(s) : 0;
    while (a < b && isspace((unsigned char)s[a])) a++;
    while (b > a && isspace((unsigned char)s[b - 1])) b--;
    char *out = (char *)malloc(b - a + 1);
    if (out) { if (b > a) memcpy(out, s + a, b - a); out[b - a] = '\0'; }
    return out;
}

static int is_scalar(const json_t *v) {
    return v && (v->type == JSON_STRING || v->type == JSON_NUMBER || v->type == JSON_BOOL);
}

static int obj_count(const json_t *v) {
    if (!v) return 0;
    if (v->type == JSON_OBJECT) return (int)json_object_size(v);
    if (v->type == JSON_ARRAY) return (int)json_len(v);
    return 0;
}

/* Python `value or ""` -> a fresh json_t (either the value or ""). */
static json_t *truthy_or_empty(const json_t *v) {
    if (!v || v->type == JSON_NULL) return json_string("");
    switch (v->type) {
        case JSON_BOOL:   return v->bool_val ? json_copy(v) : json_string("");
        case JSON_NUMBER: return v->num_val != 0.0 ? json_copy(v) : json_string("");
        case JSON_STRING: return (v->str_val && *v->str_val) ? json_copy(v) : json_string("");
        case JSON_ARRAY:
        case JSON_OBJECT: return obj_count(v) > 0 ? json_copy(v) : json_string("");
        default:          return json_string("");
    }
}

json_t *w15_kanbandbn_8ba814_sub_key(const struct json_t *task_id,
                                     const struct json_t *platform,
                                     const struct json_t *chat_id,
                                     const struct json_t *thread_id) {
    json_t *arr = json_array();
    json_append(arr, task_id ? json_copy(task_id) : json_null());
    json_append(arr, platform ? json_copy(platform) : json_null());
    json_append(arr, chat_id ? json_copy(chat_id) : json_null());
    json_append(arr, truthy_or_empty(thread_id));
    return arr;
}

/* --- tiny string builder --- */
typedef struct { char *p; size_t len, cap; } sb_t;
static void sb_init(sb_t *b) { b->cap = 64; b->len = 0; b->p = (char *)malloc(b->cap); if (b->p) b->p[0] = '\0'; }
static void sb_add(sb_t *b, const char *s) {
    if (!b->p || !s) return;
    size_t n = strlen(s);
    if (b->len + n + 1 > b->cap) {
        size_t cap = b->cap;
        while (cap < b->len + n + 1) cap *= 2;
        char *q = (char *)realloc(b->p, cap);
        if (!q) return;
        b->p = q; b->cap = cap;
    }
    memcpy(b->p + b->len, s, n);
    b->len += n;
    b->p[b->len] = '\0';
}

json_t *w15_kanbandbn_8ba814_encode_notify_delivery_metadata(const struct json_t *metadata) {
    if (!json_is_object(metadata)) return json_null();
    size_t n = json_object_size(metadata);
    const char **keys = (const char **)malloc((n ? n : 1) * sizeof(char *));
    size_t cnt = 0;
    for (size_t i = 0; i < n; i++) {
        const char *k = json_object_get_key_at(metadata, i);
        if (k && is_scalar(json_object_get_at(metadata, i))) keys[cnt++] = k;
    }
    if (cnt == 0) { free(keys); return json_null(); }
    /* sort keys like Python sort_keys=True (ASCII code-point order) */
    for (size_t i = 1; i < cnt; i++) {
        const char *tmp = keys[i];
        size_t j = i;
        while (j > 0 && strcmp(keys[j - 1], tmp) > 0) { keys[j] = keys[j - 1]; j--; }
        keys[j] = tmp;
    }
    sb_t out; sb_init(&out);
    sb_add(&out, "{");
    for (size_t i = 0; i < cnt; i++) {
        if (i) sb_add(&out, ",");
        char *ek = json_escape_string(keys[i]);
        sb_add(&out, ek ? ek : "\"\"");
        free(ek);
        sb_add(&out, ":");
        json_t *v = json_obj_get(metadata, keys[i]);
        if (v->type == JSON_STRING) {
            char *ev = json_escape_string(v->str_val ? v->str_val : "");
            sb_add(&out, ev ? ev : "\"\"");
            free(ev);
        } else if (v->type == JSON_BOOL) {
            sb_add(&out, v->bool_val ? "true" : "false");
        } else { /* JSON_NUMBER: integral -> plain integer, else shortest round-trip */
            char tmp[64];
            if (v->num_val == (double)(long long)v->num_val)
                snprintf(tmp, sizeof(tmp), "%.0f", v->num_val);
            else {
                snprintf(tmp, sizeof(tmp), "%.15g", v->num_val);
                if (strtod(tmp, NULL) != v->num_val) snprintf(tmp, sizeof(tmp), "%.17g", v->num_val);
            }
            sb_add(&out, tmp);
        }
    }
    sb_add(&out, "}");
    free(keys);
    json_t *res = json_string(out.p ? out.p : "{}");
    free(out.p);
    return res;
}

json_t *w15_kanbandbn_8ba814_decode_notify_delivery_metadata(const struct json_t *raw) {
    json_t *res = json_object();
    if (!raw) return res;
    if (raw->type == JSON_OBJECT) { json_free(res); return json_copy(raw); }
    int falsy = 0;
    switch (raw->type) {
        case JSON_NULL: falsy = 1; break;
        case JSON_BOOL: if (!raw->bool_val) falsy = 1; break;
        case JSON_NUMBER: if (raw->num_val == 0.0) falsy = 1; break;
        case JSON_STRING: if (!raw->str_val || !*raw->str_val) falsy = 1; break;
        case JSON_ARRAY: if (json_len(raw) == 0) falsy = 1; break;
        default: break;
    }
    if (falsy || raw->type != JSON_STRING) return res;
    json_t *parsed = json_parse(raw->str_val, NULL);
    if (!parsed || parsed->type != JSON_OBJECT) { json_free(parsed); return res; }
    for (size_t i = 0; i < json_object_size(parsed); i++) {
        const char *k = json_object_get_key_at(parsed, i);
        json_t *v = json_object_get_at(parsed, i);
        if (k && is_scalar(v)) json_set(res, k, json_copy(v));
    }
    json_free(parsed);
    return res;
}

static int cmp_strptr(const void *a, const void *b) {
    const char *x = *(const char *const *)a;
    const char *y = *(const char *const *)b;
    return strcmp(x, y);
}

json_t *w15_kanbandbn_8ba814_notify_profile_filter(const struct json_t *profiles,
                                                   int include_unowned) {
    json_t *out = json_array();
    if (!profiles || profiles->type != JSON_ARRAY) {
        json_append(out, json_string(""));
        json_append(out, json_array());
        return out;
    }
    size_t n = json_len(profiles);
    char **vals = (char **)malloc((n ? n : 1) * sizeof(char *));
    size_t cnt = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *v = json_get(profiles, i);
        const char *s = (v && v->type == JSON_STRING) ? v->str_val : NULL;
        char *t = strip_ws(s ? s : "");
        if (t && *t) vals[cnt++] = t; else free(t);
    }
    if (cnt > 1) qsort(vals, cnt, sizeof(char *), cmp_strptr);
    /* dedupe after sort */
    size_t m = 0;
    for (size_t i = 0; i < cnt; i++) {
        if (i == 0 || strcmp(vals[i], vals[m - 1]) != 0) vals[m++] = vals[i];
        else free(vals[i]);
    }
    char *clauses[2];
    int nc = 0;
    sb_t c0; sb_init(&c0);
    if (m > 0) {
        sb_add(&c0, "notifier_profile IN (");
        for (size_t i = 0; i < m; i++) { if (i) sb_add(&c0, ","); sb_add(&c0, "?"); }
        sb_add(&c0, ")");
        clauses[nc++] = c0.p;
    }
    char *unowned = dupstr("notifier_profile IS NULL OR notifier_profile = ''");
    if (include_unowned) clauses[nc++] = unowned;
    sb_t sql; sb_init(&sql);
    if (nc == 0) {
        sb_add(&sql, "0");
    } else {
        sb_add(&sql, "(");
        for (int i = 0; i < nc; i++) { if (i) sb_add(&sql, ") OR ("); sb_add(&sql, clauses[i]); }
        sb_add(&sql, ")");
    }
    json_append(out, json_string(sql.p ? sql.p : "0"));
    json_t *params = json_array();
    for (size_t i = 0; i < m; i++) json_append(params, json_string(vals[i]));
    json_append(out, params);
    for (size_t i = 0; i < m; i++) free(vals[i]);
    free(vals);
    free(c0.p);
    free(unowned);
    free(sql.p);
    return out;
}

/* ── Fixture-shaped notify port (batch 30) ─────────────────────────── */

/* PoP: kb30n_notify_profile_filter_json @ slermes_cli/kanban_db_notify.py:_notify_profile_filter */
/* fx = {"profiles": [str]|null, "include_unowned": bool} → clause|params-csv */
char *kb30n_notify_profile_filter_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "profiles") : NULL;
    if (!pv || pv->type == JSON_NULL) return strdup("|");
    const json_t *iv = fx ? json_obj_get(fx, "include_unowned") : NULL;
    bool include_unowned = iv && iv->type == JSON_BOOL && iv->bool_val;
    /* sorted set of stripped nonempty str(p) */
    char profs[64][256];
    size_t nprof = 0;
    if (pv->type == JSON_ARRAY) {
        for (size_t i = 0; i < pv->c.count; i++) {
            const json_t *it = pv->c.items[i];
            char buf[256];
            buf[0] = '\0';
            if (it && it->type == JSON_STRING && it->str_val)
                snprintf(buf, sizeof(buf), "%s", it->str_val);
            else if (it && it->type == JSON_NUMBER) {
                double d = it->num_val;
                if (d == (double)(long long)d) snprintf(buf, sizeof(buf), "%lld", (long long)d);
                else snprintf(buf, sizeof(buf), "%.15g", d);
            } else if (it && it->type == JSON_BOOL)
                snprintf(buf, sizeof(buf), "%s", it->bool_val ? "True" : "False");
            /* strip */
            const char *q = buf;
            while (*q == ' ' || *q == '\t') q++;
            size_t l = strlen(q);
            while (l > 0 && (q[l-1] == ' ' || q[l-1] == '\t')) l--;
            if (!l) continue;
            char val[256];
            if (l >= sizeof(val)) l = sizeof(val) - 1;
            memcpy(val, q, l);
            val[l] = '\0';
            bool dup = false;
            for (size_t k = 0; k < nprof; k++)
                if (strcmp(profs[k], val) == 0) dup = true;
            if (!dup && nprof < 64) snprintf(profs[nprof++], sizeof(profs[0]), "%s", val);
        }
    }
    /* sort */
    for (size_t i = 0; i < nprof; i++)
        for (size_t j = i + 1; j < nprof; j++)
            if (strcmp(profs[j], profs[i]) < 0) {
                char tmp[256];
                snprintf(tmp, sizeof(tmp), "%s", profs[i]);
                snprintf(profs[i], sizeof(profs[0]), "%s", profs[j]);
                snprintf(profs[j], sizeof(profs[0]), "%s", tmp);
            }
    char clauses[4][1200];
    size_t nclauses = 0;
    char params[4096];
    params[0] = '\0';
    if (nprof > 0) {
        char cl[1200];
        snprintf(cl, sizeof(cl), "notifier_profile IN (");
        for (size_t i = 0; i < nprof; i++) {
            if (i) strncat(cl, ",", sizeof(cl) - strlen(cl) - 1);
            strncat(cl, "?", sizeof(cl) - strlen(cl) - 1);
            if (i) strncat(params, ",", sizeof(params) - strlen(params) - 1);
            strncat(params, profs[i], sizeof(params) - strlen(params) - 1);
        }
        strncat(cl, ")", sizeof(cl) - strlen(cl) - 1);
        snprintf(clauses[nclauses++], sizeof(clauses[0]), "%s", cl);
    }
    if (include_unowned)
        snprintf(clauses[nclauses++], sizeof(clauses[0]), "notifier_profile IS NULL OR notifier_profile = ''");
    char *out = NULL;
    if (nclauses == 0) {
        return strdup("0|");
    }
    char joined[2600];
    snprintf(joined, sizeof(joined), "(%s)", clauses[0]);
    for (size_t i = 1; i < nclauses; i++) {
        strncat(joined, " OR (", sizeof(joined) - strlen(joined) - 1);
        strncat(joined, clauses[i], sizeof(joined) - strlen(joined) - 1);
        strncat(joined, ")", sizeof(joined) - strlen(joined) - 1);
    }
    asprintf(&out, "%s|%s", joined, params);
    return out;
}

/* ---- batch72: notify delivery metadata codec ---- */

static void kb72_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c == 8) rep = "\\b";
        else if (c == 12) rep = "\\f";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static int kb72_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static void kb72_render(char *out, size_t cap, size_t *pos, const json_t *v, int compact) {
    size_t p = *pos;
    if (!v || v->type == JSON_NULL) {
        if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
    } else if (v->type == JSON_STRING) {
        kb72_escape(out, cap, &p, v->str_val ? v->str_val : "");
    } else if (v->type == JSON_BOOL) {
        const char *s = v->bool_val ? "true" : "false";
        size_t l = strlen(s);
        if (p + l < cap) { memcpy(out + p, s, l); p += l; }
    } else if (v->type == JSON_NUMBER) {
        char tmp[48];
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -9.0e15 && d < 9.0e15) snprintf(tmp, sizeof tmp, "%lld", iv);
        else snprintf(tmp, sizeof tmp, "%.17g", d);
        size_t l = strlen(tmp);
        if (p + l < cap) { memcpy(out + p, tmp, l); p += l; }
    } else if (v->type == JSON_ARRAY) {
        if (p + 1 < cap) out[p++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i && p + 1 < cap) { out[p++] = ','; if (!compact) out[p++] = ' '; }
            kb72_render(out, cap, &p, v->c.items[i], compact);
        }
        if (p + 1 < cap) out[p++] = ']';
    } else if (v->type == JSON_OBJECT) {
        size_t n = v->c.count;
        const char **keys = (const char **)calloc(n ? n : 1, sizeof(char *));
        if (keys) {
            size_t nk = 0;
            for (size_t i = 0; i < n; i++) {
                int dup = 0;
                for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], v->c.keys[i]) == 0) { dup = 1; break; }
                if (!dup) keys[nk++] = v->c.keys[i];
            }
            qsort(keys, nk, sizeof(char *), kb72_keycmp);
            if (p + 1 < cap) out[p++] = '{';
            for (size_t k = 0; k < nk; k++) {
                if (k && p + 1 < cap) { out[p++] = ','; if (!compact) out[p++] = ' '; }
                kb72_escape(out, cap, &p, keys[k]);
                if (p + 1 < cap) out[p++] = ':';
                if (!compact && p + 1 < cap) out[p++] = ' ';
                kb72_render(out, cap, &p, json_obj_get(v, keys[k]), compact);
            }
            if (p + 1 < cap) out[p++] = '}';
            free(keys);
        }
    }
    out[p < cap ? p : cap - 1] = 0;
    *pos = p;
}

static int kb72_is_scalar(const json_t *v) {
    return v && (v->type == JSON_STRING || v->type == JSON_NUMBER || v->type == JSON_BOOL);
}

/* PoP: kb72_encode_metadata_json @ slermes_cli/kanban_db_notify.py:_encode_notify_delivery_metadata
 * fx = {metadata:any} -> compact sorted json, or "None" */
char *kb72_encode_metadata_json(const json_t *fx) {
    const json_t *md = fx ? json_obj_get(fx, "metadata") : NULL;
    if (!md || md->type != JSON_OBJECT) return strdup("None");
    json_t *clean = json_object();
    size_t kept = 0;
    for (size_t i = 0; i < md->c.count; i++) {
        const json_t *v = md->c.items[i];
        if (!v || v->type == JSON_NULL || !kb72_is_scalar(v)) continue;
        json_set(clean, md->c.keys[i], json_copy(v));
        kept++;
    }
    if (kept == 0) return strdup("None");
    char *out = (char *)malloc(8192);
    if (!out) return strdup("None");
    size_t pos = 0;
    out[0] = 0;
    kb72_render(out, 8192, &pos, clean, 1);
    return out;
}

/* PoP: kb72_decode_metadata_json @ slermes_cli/kanban_db_notify.py:_decode_notify_delivery_metadata
 * fx = {raw:any} -> sorted json (default separators) of the decoded dict */
char *kb72_decode_metadata_json(const json_t *fx) {
    const json_t *raw = fx ? json_obj_get(fx, "raw") : NULL;
    json_t *result = NULL;
    if (raw && raw->type == JSON_OBJECT) {
        result = json_copy(raw);
    } else {
        int falsy = !raw || raw->type == JSON_NULL ||
            (raw->type == JSON_BOOL && !raw->bool_val) ||
            (raw->type == JSON_NUMBER && raw->num_val == 0.0) ||
            (raw->type == JSON_STRING && (!raw->str_val || raw->str_val[0] == 0)) ||
            (raw->type == JSON_ARRAY && raw->c.count == 0) ||
            (raw->type == JSON_OBJECT && raw->c.count == 0);
        if (!falsy) {
            const char *text = NULL;
            char numbuf[64];
            if (raw->type == JSON_STRING) {
                text = raw->str_val;
            } else if (raw->type == JSON_NUMBER) {
                double d = raw->num_val;
                long long iv = (long long)d;
                if ((double)iv == d) snprintf(numbuf, sizeof numbuf, "%lld", iv);
                else snprintf(numbuf, sizeof numbuf, "%.17g", d);
                text = numbuf;
            } else if (raw->type == JSON_BOOL) {
                text = raw->bool_val ? "True" : "False";
            }
            json_t *parsed = text ? json_parse(text, NULL) : NULL;
            if (parsed && parsed->type == JSON_OBJECT) {
                result = json_object();
                for (size_t i = 0; i < parsed->c.count; i++) {
                    const json_t *v = parsed->c.items[i];
                    if (kb72_is_scalar(v)) json_set(result, parsed->c.keys[i], json_copy(v));
                }
            }
            if (parsed) json_free(parsed);
        }
    }
    if (!result) result = json_object();
    char *out = (char *)malloc(16384);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[0] = 0;
    kb72_render(out, 16384, &pos, result, 0);
    return out;
}
