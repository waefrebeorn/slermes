/* gate: real__agent_model_metadata_py___load_context_cache
 *
 * The fixture IS the cache file's bytes. The harness writes it into a fresh temp home,
 * points HERMES_HOME at that home, calls the port, and prints a canonical SORTED
 * "key=value;..." list -- sorted because YAML/libjson key order is not the question here;
 * the CONTENT of the returned dict is.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern json_t *mm_load_context_cache(void);

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _load_context_cache <cache-file-bytes>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_load_context_cache");
        char home[512];
        snprintf(home, sizeof home, "%s/wc_home_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        char path[600];
        snprintf(path, sizeof path, "%s/context_length_cache.yaml", home);

        _mkdir(home);   /* exists is fine */
        /* The command line cannot carry a BOM (Windows converts it to '?'), so a fixture
         * written as "@bom:<yaml>" is written with the three UTF-8 BOM bytes in front. */
        const char *payload = argv[i];
        int want_bom = 0;
        if (strncmp(payload, "@bom:", 5) == 0) { payload += 5; want_bom = 1; }
        FILE *f = fopen(path, "wb");
        if (f) {
            if (want_bom) { fputc(0xEF, f); fputc(0xBB, f); fputc(0xBF, f); }
            fwrite(payload, 1, strlen(payload), f);
            fclose(f);
        }
        if (getenv("WC_RAW"))
            fprintf(stderr, "HOME=%s write=%s len=%zu bytes=%02x %02x %02x\n", home, f ? "ok" : "FAILED",
                    strlen(argv[i]), (unsigned char)argv[i][0], (unsigned char)argv[i][1], (unsigned char)argv[i][2]);
        setenv("HERMES_HOME", home, 1);

        json_t *cache = mm_load_context_cache();
        char *line = NULL;
        size_t cap = 0;
        FILE *ms = open_memstream(&line, &cap);
        if (ms && cache && cache->type == JSON_OBJECT) {
            const char **items = calloc(cache->c.count ? cache->c.count : 1, sizeof *items);
            for (size_t q = 0; q < cache->c.count; q++) {
                char *v = json_serialize(cache->c.items[q]);
                char *pair = NULL;
                if (asprintf(&pair, "%s=%s", cache->c.keys[q], v ? v : "null") < 0) pair = NULL;
                free(v);
                items[q] = pair;
            }
            qsort(items, cache->c.count, sizeof *items, cmp_str);
            for (size_t q = 0; q < cache->c.count; q++) {
                if (q) fputc(';', ms);
                fputs(items[q] ? items[q] : "", ms);
                free((void *)items[q]);
            }
            free(items);
        }
        if (ms) fclose(ms);
        WCUP_VALSTR((line && *line) ? line : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(line);
        json_free(cache);
        remove(path);
        _rmdir(home);
        WCUP_END("_load_context_cache");
    }
    return 0;
}
