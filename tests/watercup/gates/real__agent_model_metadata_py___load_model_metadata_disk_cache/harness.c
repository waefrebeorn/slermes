/* gate: real__agent_model_metadata_py___load_model_metadata_disk_cache
 *
 * Fixture: {"home":..., "file": "<json text>"|null}. Prints the kept entries as sorted key=json
 * pairs, or EMPTY. A non-dict value is DROPPED (the reference's isinstance filter), a non-dict
 * top level and unparseable text both give {}, and a BOM is tolerated (utf-8-sig).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern json_t *mm_load_model_metadata_disk_cache(void);
extern char *mm_get_model_metadata_cache_path(void);

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: <{\"home\":..,\"file\":..}>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_load_model_metadata_disk_cache");
        json_t *spec = json_parse(argv[i], NULL);
        char home[512];
        snprintf(home, sizeof home, "%s/wc_lm_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        _mkdir(home);
        char cd[600];
        snprintf(cd, sizeof cd, "%s/cache", home);
        _mkdir(cd);
        setenv("HERMES_HOME", home, 1);
        char *path = mm_get_model_metadata_cache_path();
        json_t *fv = spec ? json_obj_get(spec, "file") : NULL;
        if (fv && fv->type == JSON_STRING) {
            FILE *f = fopen(path, "wb");
            if (f) { fputs(fv->str_val, f); fclose(f); }
        }
        json_t *doc = mm_load_model_metadata_disk_cache();
        char *line = NULL; size_t cap = 0;
        FILE *ms = open_memstream(&line, &cap);
        const char **rows = calloc(doc->c.count ? doc->c.count : 1, sizeof *rows);
        for (size_t q = 0; q < doc->c.count; q++) {
            char *v = json_serialize(doc->c.items[q]);
            asprintf((char **)&rows[q], "%s=%s", doc->c.keys[q], v ? v : "");
            free(v);
        }
        qsort(rows, doc->c.count, sizeof *rows, cmp_str);
        for (size_t q = 0; q < doc->c.count; q++) {
            if (q) fputc(';', ms);
            fputs(rows[q] ? rows[q] : "", ms);
            free((void *)rows[q]);
        }
        free(rows);
        if (ms) fclose(ms);
        WCUP_VALSTR((line && *line) ? line : "EMPTY");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(line);
        json_free(doc);
        remove(path);
        free(path);
        json_free(spec);
        _rmdir(cd);
        _rmdir(home);
        WCUP_END("_load_model_metadata_disk_cache");
    }
    return 0;
}
