/* gate: real__agent_context_pin_py__advertised_context_length
 *
 * Fixture: {"i":<n>, "cache":[{"model","base_url","length"}], "disk":{model:{"context_length":N}},
 *           "model":"...", "base_url":"..."}.
 * Both sides write their own caches into a FRESH home (via their own save/write helpers, never by
 * hand), then ask the same question. Cup: "<n>" or "None".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "noc_w6_contextpin_633375.h"

/* The savers do not create their parents; a home that does not exist means the write silently
 * vanishes and every cache fixture falls through to the catalogue. */
static void mkpath(const char *path) {
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", path);
    for (char *q = dir + 1; *q; q++) {
        if (*q == '/' || *q == '\\') {
            char save = *q; *q = '\0';
            mkdir(dir, 0777);
            *q = save;
        }
    }
    mkdir(dir, 0777);
}

extern void mm_save_context_length(const char *model, const char *base_url, long length, const char *source);
extern char *mm_get_model_metadata_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness advertised_context_length <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("advertised_context_length");
        json_t *spec = json_parse(argv[i], NULL);
        char home[1024];
        /* getcwd(), not TMPDIR: TMPDIR is a POSIX path (/tmp) that a native Windows binary
         * resolves against the current drive, so mkdir and fopen disagree about where it is. */
        char cwd[512] = ".";
        getcwd(cwd, sizeof cwd);
        snprintf(home, sizeof home, "%s\\wc_acl_c_%d", cwd, i);
        setenv("HERMES_HOME", home, 1);
        mkpath(home);

        json_t *cache = spec ? json_obj_get(spec, "cache") : NULL;
        for (size_t k = 0; cache && cache->type == JSON_ARRAY && k < cache->c.count; k++) {
            json_t *e = cache->c.items[k];
            mm_save_context_length(json_get_str(e, "model", ""), json_get_str(e, "base_url", ""),
                                   (long)json_get_num(e, "length", 0), "");
        }
        json_t *disk = spec ? json_obj_get(spec, "disk") : NULL;
        if (disk && disk->type == JSON_OBJECT) {
            /* mkdir the cache dir, then write the doc the loader reads */
            char *path = mm_get_model_metadata_cache_path();
            if (path) {
                char dir[1024];
                snprintf(dir, sizeof dir, "%s", path);
                for (char *q = dir + 1; *q; q++) {
                    if (*q == '/' || *q == '\\') {
                        char save = *q; *q = '\0';
                        mkdir(dir, 0777);
                        *q = save;
                    }
                }
                char *txt = json_dumps(disk, 0);
                if (txt) {
                    FILE *f = fopen(path, "wb");
                    if (f) { fputs(txt, f); fclose(f); }
                    free(txt);
                }
                free(path);
            }
        }

        long v = w6_contextpin_633375_advertised_context_length(json_get_str(spec, "model", ""),
                                                                json_get_str(spec, "base_url", ""));
        char buf[64];
        if (v >= 0) snprintf(buf, sizeof buf, "%ld", v);
        else snprintf(buf, sizeof buf, "None");
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("advertised_context_length");
    }
    return 0;
}
