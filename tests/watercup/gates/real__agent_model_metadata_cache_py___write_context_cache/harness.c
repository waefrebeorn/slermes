/* gate: real__agent_model_metadata_cache_py___write_context_cache
 *
 * Fixture: {"cache": {...}, "confirmed": {...} | null}. The harness writes through the port
 * into a fresh temp home, then reads the file BACK WITH ITS OWN PARSER and prints a
 * canonical sorted list of what was persisted -- so the comparison covers the dump, the
 * atomic replace and the reader together, and neither side can pass by agreeing on a file
 * that no one can read back.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern int mm_write_context_cache(const json_t *cache, const json_t *confirmed);
extern json_t *mm_load_context_cache_document(void);

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* Collect "section.key=value" for every section, then sort the WHOLE list: the reference
 * sorts across sections, so sorting per section would differ whenever two sections both
 * have entries. */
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
        fputs("usage: harness _write_context_cache <{\"cache\":..,\"confirmed\":..}>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_write_context_cache");
        json_t *spec = json_parse(argv[i], NULL);
        json_t *cache = spec ? json_obj_get(spec, "cache") : NULL;
        json_t *conf = spec ? json_obj_get(spec, "confirmed") : NULL;

        char home[512], path[600];
        snprintf(home, sizeof home, "%s/wc_wr_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        snprintf(path, sizeof path, "%s/context_length_cache.yaml", home);
        _mkdir(home);
        setenv("HERMES_HOME", home, 1);

        int rc = mm_write_context_cache(cache, conf);

        char *line = NULL;
        size_t cap = 0;
        FILE *ms = open_memstream(&line, &cap);
        if (rc == 0) {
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
        } else {
            fputs("WRITE_FAILED", ms);
        }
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
        WCUP_END("_write_context_cache");
    }
    return 0;
}
