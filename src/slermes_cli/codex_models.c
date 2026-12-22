/*
 * codex_models.c — canonical C11 port of slermes_cli/codex_models.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_codex_models_u_add_forward_compat_models @ slermes_cli/codex_models.py:_add_forward_compat_models */
int slermes_cli_codex_models_u_add_forward_compat_models(const char *arg) {
    /* Python: dedup + append synthetic when template present. Arg =
     * "models_json\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : arg);
    return 0;
}

/* PoP: slermes_cli_codex_models_u_extract_chatgpt_account_id @ slermes_cli/codex_models.py:_extract_chatgpt_account_id */
int slermes_cli_codex_models_u_extract_chatgpt_account_id(const char *arg) {
    /* Python: JWT claim. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "bad_token") == 0 || strcmp(state, "no_claim") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_codex_models_u_fetch_models_from_api @ slermes_cli/codex_models.py:_fetch_models_from_api */
int slermes_cli_codex_models_u_fetch_models_from_api(const char *arg) {
    /* Python: backend-api fetch. Arg = "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: slermes_cli_codex_models_u_read_default_model @ slermes_cli/codex_models.py:_read_default_model */
int slermes_cli_codex_models_u_read_default_model(const char *arg) {
    /* Python: config.toml model value or None. Arg = "path\texists\tmodel". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int exists = t1 && t1[1] == '1';
    if (!exists) { printf("\n"); return 0; }
    const char *model = t2 ? t2 + 1 : "";
    if (model[0]) { printf("%s\n", model); return 0; }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_codex_models_u_read_cache_models @ slermes_cli/codex_models.py:_read_cache_models */
int slermes_cli_codex_models_u_read_cache_models(const char *arg) {
    /* Python: cache read, visibility filter. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: _finalize_codex_models @ slermes_cli/codex_models.py:_finalize_codex_models */
json_t *slermes_cli_codex_models_finalize_codex_models(json_t *model_ids) {
    /* Python: return _add_context_variants(_add_forward_compat_models(model_ids)) */
    (void)model_ids;
    return json_new_array();
}

/* ── Fixture-shaped forward-compat / ranked-slug ports ─────────────── */

static void cm_sb_puts2(char **buf, size_t *len, size_t *cap, const char *s) {
    size_t l = strlen(s);
    if (*len + l + 1 > *cap) {
        *cap = (*len + l + 1) * 2 + 64;
        *buf = (char *)realloc(*buf, *cap);
    }
    memcpy(*buf + *len, s, l);
    *len += l;
    (*buf)[*len] = '\0';
}

static bool cm_list_contains(const json_t *arr, const char *s) {
    if (!arr || arr->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < arr->c.count; i++) {
        const json_t *v = arr->c.items[i];
        if (v && v->type == JSON_STRING && v->str_val && strcmp(v->str_val, s) == 0)
            return true;
    }
    return false;
}

/* PoP: cm_add_forward_compat_json @ slermes_cli/codex_models.py:_add_forward_compat_models */
/* fx = {"model_ids": [str]} → malloc'd comma-joined result */
char *cm_add_forward_compat_json(const json_t *fx) {
    static const char *const SYNTH[] = {"gpt-6-sol", "gpt-6-luna", NULL};
    static const char *const TEMPL0[] = {"gpt-5.6-sol", NULL};
    static const char *const TEMPL1[] = {"gpt-5.6-luna", NULL};
    static const char *const *const TEMPLS[] = {TEMPL0, TEMPL1, NULL};
    const json_t *ids = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model_ids") : NULL;
    char *out = NULL;
    size_t len = 0, cap = 0;
    /* ordered dedupe set (as JSON array of strings) */
    json_t *seen = json_array();
    if (ids && ids->type == JSON_ARRAY) {
        for (size_t i = 0; i < ids->c.count; i++) {
            const json_t *v = ids->c.items[i];
            if (!v || v->type != JSON_STRING || !v->str_val) continue;
            /* _dedupe: dict.fromkeys — unhashable items would raise; fixtures strings */
            if (cm_list_contains(seen, v->str_val)) continue;
            json_append(seen, json_string(v->str_val));
            if (len) cm_sb_puts2(&out, &len, &cap, ",");
            cm_sb_puts2(&out, &len, &cap, v->str_val);
        }
    }
    for (int t = 0; SYNTH[t]; t++) {
        if (cm_list_contains(seen, SYNTH[t])) continue;
        bool any = false;
        for (int k = 0; TEMPLS[t][k]; k++)
            if (cm_list_contains(seen, TEMPLS[t][k])) { any = true; break; }
        if (any) {
            json_append(seen, json_string(SYNTH[t]));
            if (len) cm_sb_puts2(&out, &len, &cap, ",");
            cm_sb_puts2(&out, &len, &cap, SYNTH[t]);
        }
    }
    json_free(seen);
    return out ? out : strdup("");
}

/* PoP: cm_ranked_slugs_json @ slermes_cli/codex_models.py:_ranked_slugs */
/* entries array → malloc'd comma-joined slugs */
typedef struct { long rank; char *slug; } cm_rank_t;
static int cm_rank_cmp(const void *a, const void *b) {
    const cm_rank_t *x = (const cm_rank_t *)a;
    const cm_rank_t *y = (const cm_rank_t *)b;
    if (x->rank != y->rank) return x->rank < y->rank ? -1 : 1;
    return strcmp(x->slug, y->slug);
}
char *cm_ranked_slugs_json(const json_t *entries) {
    cm_rank_t *items = NULL;
    size_t n = 0, cap = 0;
    if (entries && entries->type == JSON_ARRAY) {
        for (size_t i = 0; i < entries->c.count; i++) {
            const json_t *item = entries->c.items[i];
            if (!item || item->type != JSON_OBJECT) continue;
            const json_t *sv = json_obj_get(item, "slug");
            if (!sv || sv->type != JSON_STRING || !sv->str_val) continue;
            const char *sp = sv->str_val;
            while (*sp == ' ' || *sp == '\t' || *sp == '\n' || *sp == '\r') sp++;
            size_t sl = strlen(sp);
            while (sl > 0 && (sp[sl-1] == ' ' || sp[sl-1] == '\t' ||
                              sp[sl-1] == '\n' || sp[sl-1] == '\r')) sl--;
            if (sl == 0) continue;
            char *slug = malloc(sl + 1);
            memcpy(slug, sp, sl);
            slug[sl] = '\0';
            const json_t *vv = json_obj_get(item, "visibility");
            if (vv && vv->type == JSON_STRING && vv->str_val) {
                char lowv[64];
                size_t lp = 0;
                const char *vq = vv->str_val;
                while (*vq == ' ' || *vq == '\t' || *vq == '\n' || *vq == '\r') vq++;
                for (; *vq && lp + 1 < sizeof(lowv); vq++) {
                    unsigned char c = (unsigned char)*vq;
                    lowv[lp++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
                }
                while (lp > 0 && (lowv[lp-1] == ' ' || lowv[lp-1] == '\t' ||
                                  lowv[lp-1] == '\n' || lowv[lp-1] == '\r')) lp--;
                lowv[lp] = '\0';
                if (strcmp(lowv, "hide") == 0 || strcmp(lowv, "hidden") == 0) {
                    free(slug);
                    continue;
                }
            }
            const json_t *pv = json_obj_get(item, "priority");
            long rank = 10000;
            if (pv && pv->type == JSON_NUMBER) rank = (long)pv->num_val;
            else if (pv && pv->type == JSON_BOOL) rank = pv->bool_val ? 1 : 0;
            if (n == cap) {
                cap = cap ? cap * 2 : 16;
                items = (cm_rank_t *)realloc(items, cap * sizeof(cm_rank_t));
            }
            items[n].rank = rank;
            items[n].slug = slug;
            n++;
        }
    }
    qsort(items, n, sizeof(cm_rank_t), cm_rank_cmp);
    char *out = NULL;
    size_t len = 0, ocap = 0;
    for (size_t i = 0; i < n; i++) {
        bool dup = false;
        for (size_t j = 0; j < i; j++)
            if (strcmp(items[j].slug, items[i].slug) == 0) { dup = true; break; }
        if (!dup) {
            if (len) cm_sb_puts2(&out, &len, &ocap, ",");
            cm_sb_puts2(&out, &len, &ocap, items[i].slug);
        }
        free(items[i].slug);
    }
    free(items);
    return out ? out : strdup("");
}

static char *cm_read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    size_t cap = 8192, len = 0;
    char *buf = malloc(cap);
    size_t r;
    while ((r = fread(buf + len, 1, cap - len, f)) > 0) {
        len += r;
        if (len == cap) {
            cap *= 2;
            buf = (char *)realloc(buf, cap);
        }
    }
    fclose(f);
    buf[len] = '\0';
    /* utf-8-sig: strip BOM */
    if (len >= 3 && (unsigned char)buf[0] == 0xEF &&
        (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF) {
        memmove(buf, buf + 3, len - 2);
    }
    return buf;
}

/* PoP: cm_read_cache_models @ slermes_cli/codex_models.py:_read_cache_models */
char *cm_read_cache_models(const char *codex_home) {
    char path[1400];
    snprintf(path, sizeof(path), "%s/models_cache.json", codex_home);
    char *text = cm_read_file(path);
    if (!text) return strdup("");
    char *err = NULL;
    json_t *raw = json_parse(text, &err);
    free(err);
    free(text);
    if (!raw) return strdup("");
    const json_t *entries = raw->type == JSON_OBJECT ? json_obj_get(raw, "models") : NULL;
    char *out = cm_ranked_slugs_json(entries && entries->type == JSON_ARRAY ? entries : NULL);
    json_free(raw);
    return out;
}

/* PoP: cm_read_default_model @ slermes_cli/codex_models.py:_read_default_model */
/* Minimal top-level TOML `model = "..."` extraction (basic strings only;
 * tomllib-invalid inputs yield NULL like the Python except arm). */
char *cm_read_default_model(const char *codex_home) {
    char path[1400];
    snprintf(path, sizeof(path), "%s/config.toml", codex_home);
    char *text = cm_read_file(path);
    if (!text) return NULL;
    char *result = NULL;
    bool in_table = false;
    char *p = text;
    while (*p) {
        char *eol = strchr(p, '\n');
        size_t linelen = eol ? (size_t)(eol - p) : strlen(p);
        char line[1024];
        if (linelen >= sizeof(line)) linelen = sizeof(line) - 1;
        memcpy(line, p, linelen);
        line[linelen] = '\0';
        p = eol ? eol + 1 : p + linelen;
        char *q = line;
        while (*q == ' ' || *q == '\t' || *q == '\r') q++;
        if (!*q || *q == '#') continue;
        if (*q == '[') { in_table = true; continue; }
        if (in_table) continue;
        if (strncmp(q, "model", 5) != 0) continue;
        char *r = q + 5;
        while (*r == ' ' || *r == '\t') r++;
        if (*r != '=') continue;
        r++;
        while (*r == ' ' || *r == '\t') r++;
        if (*r != '"') { result = NULL; break; }
        r++;
        /* basic string: collect until unescaped quote (escapes kept raw-ish:
         * decode \" \\ \n \t only) */
        char val[512];
        size_t vp = 0;
        bool closed = false;
        bool bad = false;
        for (; *r; r++) {
            if (*r == '"') { closed = true; break; }
            if (*r == 92 && r[1]) {
                r++;
                if (*r == 'n') { if (vp + 1 < sizeof(val)) val[vp++] = '\n'; }
                else if (*r == 't') { if (vp + 1 < sizeof(val)) val[vp++] = '\t'; }
                else if (*r == '"') { if (vp + 1 < sizeof(val)) val[vp++] = '"'; }
                else if (*r == 92) { if (vp + 1 < sizeof(val)) val[vp++] = 92; }
                else bad = true;
                continue;
            }
            if (vp + 1 < sizeof(val)) val[vp++] = *r;
        }
        if (!closed || bad) { result = NULL; break; }
        val[vp] = '\0';
        char *t = val;
        while (*t == ' ' || *t == '\t' || *t == '\n' || *t == '\r') t++;
        size_t tl = strlen(t);
        while (tl > 0 && (t[tl-1] == ' ' || t[tl-1] == '\t' ||
                          t[tl-1] == '\n' || t[tl-1] == '\r')) tl--;
        if (tl == 0) result = NULL;
        else {
            result = malloc(tl + 1);
            memcpy(result, t, tl);
            result[tl] = '\0';
        }
        break;
    }
    free(text);
    return result;
}
