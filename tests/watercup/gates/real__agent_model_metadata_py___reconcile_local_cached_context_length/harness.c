/* gate: real__agent_model_metadata_py___reconcile_local_cached_context_length
 *
 * Fixture: {"file": "...", "model":..., "base_url":..., "cached":N, "live":N|null}.
 * "live" is injected through mm_set_local_probe_hook (null -> a probe that fails, i.e. Python
 * None). The cup prints the RETURN value and what survived on disk, so the policy is
 * measured directly: keep on failure/agreement, invalidate on disagreement, re-persist only
 * at/above 64_000, and return the LIVE number even when it is too small.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern int mm_reconcile_local_cached_context_length(const char *model, const char *base_url, int cached, const char *api_key);
extern void mm_set_local_probe_hook(int (*fn)(const char *, const char *, const char *));
extern json_t *mm_load_context_cache_document(void);

static int g_live = -1;
static int probe_stub(const char *model, const char *base_url, const char *api_key) {
    (void)model; (void)base_url; (void)api_key;
    return g_live;
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}
typedef struct { char **v; size_t n, cap; } pairs_t;
static void pairs_push(pairs_t *p, char *s) {
    if (p->n == p->cap) {
        size_t nc = p->cap ? p->cap * 2 : 8;
        char **nv = realloc(p->v, nc * sizeof *nv);
        if (!nv) return;
        p->v = nv; p->cap = nc;
    }
    p->v[p->n++] = s;
}
static void collect_section(json_t *doc, const char *section, pairs_t *out) {
    json_t *sec = json_obj_get(doc, section);
    if (!sec || sec->type != JSON_OBJECT) return;
    for (size_t i = 0; i < sec->c.count; i++) {
        char *v = json_serialize(sec->c.items[i]);
        char *pair = NULL;
        if (asprintf(&pair, "%s.%s=%s", section, sec->c.keys[i], v ? v : "null") < 0) pair = NULL;
        free(v);
        if (pair) pairs_push(out, pair);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _reconcile_local_cached_context_length <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    mm_set_local_probe_hook(probe_stub);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_reconcile_local_cached_context_length");
        json_t *spec = json_parse(argv[i], NULL);
        const char *file = spec ? json_get_str(spec, "file", "") : "";
        const char *model = spec ? json_get_str(spec, "model", "") : "";
        const char *url = spec ? json_get_str(spec, "base_url", "") : "";
        int cached = spec ? (int)json_get_num(spec, "cached", 0) : 0;
        json_t *lv = spec ? json_obj_get(spec, "live") : NULL;
        g_live = (lv && lv->type == JSON_NUMBER) ? (int)lv->num_val : -1;

        char home[512], path[600];
        snprintf(home, sizeof home, "%s/wc_rc_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        snprintf(path, sizeof path, "%s/context_length_cache.yaml", home);
        _mkdir(home);
        if (file && *file) {
            FILE *f = fopen(path, "wb");
            if (f) { fwrite(file, 1, strlen(file), f); fclose(f); }
        }
        setenv("HERMES_HOME", home, 1);

        int ret = mm_reconcile_local_cached_context_length(model, url, cached, "");

        char *line = NULL;
        size_t cap = 0;
        FILE *ms = open_memstream(&line, &cap);
        fprintf(ms, "ret=%d|", ret);
        pairs_t pairs = { NULL, 0, 0 };
        json_t *doc = mm_load_context_cache_document();
        collect_section(doc, "context_lengths", &pairs);
        collect_section(doc, "bedrock_confirmed_v1", &pairs);
        json_free(doc);
        qsort(pairs.v, pairs.n, sizeof *pairs.v, cmp_str);
        for (size_t q = 0; q < pairs.n; q++) {
            if (q) fputc(';', ms);
            fputs(pairs.v[q], ms);
            free(pairs.v[q]);
        }
        free(pairs.v);
        if (ms) fclose(ms);
        WCUP_VALSTR((line && *line) ? line : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(line);
        json_free(spec);
        remove(path);
        _rmdir(home);
        WCUP_END("_reconcile_local_cached_context_length");
    }
    return 0;
}
