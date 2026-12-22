/* gate: real__agent_model_metadata_py__save_context_length
 *
 * Fixture: {"file": "<initial yaml>", "model":..., "base_url":..., "length":N, "source":"..."}.
 * The harness writes the initial cache into a fresh temp home, calls the port, and prints a
 * canonical sorted list of what ended up on disk -- so the cup covers the guards, the alias
 * revocation, the no-op skip and the YAML write together.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern void mm_save_context_length(const char *model, const char *base_url, long length,
                                   const char *source);
extern json_t *mm_load_context_cache_document(void);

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
        fputs("usage: harness save_context_length <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("save_context_length");
        json_t *spec = json_parse(argv[i], NULL);
        const char *file = spec ? json_get_str(spec, "file", "") : "";
        const char *model = spec ? json_get_str(spec, "model", "") : "";
        const char *url = spec ? json_get_str(spec, "base_url", "") : "";
        const char *src = spec ? json_get_str(spec, "source", "") : "";
        long length = spec ? (long)json_get_num(spec, "length", 0) : 0;

        char home[512], path[600];
        snprintf(home, sizeof home, "%s/wc_sv_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        snprintf(path, sizeof path, "%s/context_length_cache.yaml", home);
        _mkdir(home);
        if (file && *file) {
            FILE *f = fopen(path, "wb");
            if (f) { fwrite(file, 1, strlen(file), f); fclose(f); }
        }
        setenv("HERMES_HOME", home, 1);

        mm_save_context_length(model, url, length, src);

        char *line = NULL;
        size_t cap = 0;
        FILE *ms = open_memstream(&line, &cap);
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
        WCUP_END("save_context_length");
    }
    return 0;
}
