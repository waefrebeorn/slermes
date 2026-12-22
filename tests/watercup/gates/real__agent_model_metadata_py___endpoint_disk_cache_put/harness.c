/* gate: real__agent_model_metadata_py___endpoint_disk_cache_put
 *
 * Fixture: {"entries":[{"key","age","models"}], "raw_file"?, "normalized", "models":<json>}.
 * Prints the memo afterwards: surviving keys sorted, each as key=[<fields IN FILE ORDER>] and the
 * models value. The field ORDER is the point -- this memo writes {at, models}, the opposite of
 * the local-probe memo's {value, ts} -- and the stamp VALUE is never compared, only its presence.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern void mm_endpoint_disk_cache_put(const char *normalized, const json_t *models);
extern char *mm_get_endpoint_metadata_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _endpoint_disk_cache_put <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_endpoint_disk_cache_put");
        json_t *spec = json_parse(argv[i], NULL);
        char home[512];
        snprintf(home, sizeof home, "%s/wc_ep_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        _mkdir(home);
        char pd[600];
        snprintf(pd, sizeof pd, "%s/cache", home);
        _mkdir(pd);
        setenv("HERMES_HOME", home, 1);
        char *path = mm_get_endpoint_metadata_cache_path();

        const char *raw = spec ? json_get_str(spec, "raw_file", "") : "";
        if (raw && *raw) {
            FILE *f = fopen(path, "wb");
            if (f) { fputs(raw, f); fclose(f); }
        } else {
            double now = (double)time(NULL);
            json_t *doc = json_object();
            json_t *es = spec ? json_obj_get(spec, "entries") : NULL;
            for (size_t q = 0; es && q < es->c.count; q++) {
                json_t *e = es->c.items[q];
                json_t *entry = json_object();
                json_set(entry, "at", json_number(now - json_get_num(e, "age", 0)));
                json_t *m = json_obj_get(e, "models");
                json_set(entry, "models", m ? json_copy(m) : json_null());
                json_set(doc, json_get_str(e, "key", ""), entry);
            }
            char *text = json_serialize(doc);
            FILE *f = fopen(path, "wb");
            if (f) { if (text) fputs(text, f); fclose(f); }
            free(text);
            json_free(doc);
        }

        mm_endpoint_disk_cache_put(spec ? json_get_str(spec, "normalized", "") : "",
                                   spec ? json_obj_get(spec, "models") : NULL);

        char *line = NULL; size_t cap = 0;
        FILE *ms = open_memstream(&line, &cap);
        FILE *f = fopen(path, "rb");
        char *buf = NULL;
        if (f) {
            fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
            if (n > 0) { buf = malloc((size_t)n + 1); if (buf) { size_t g = fread(buf,1,(size_t)n,f); buf[g]=0; } }
            fclose(f);
        }
        json_t *doc = buf ? json_parse(buf, NULL) : NULL;
        free(buf);
        if (doc && doc->type == JSON_OBJECT) {
            const char **rows = calloc(doc->c.count ? doc->c.count : 1, sizeof *rows);
            for (size_t q = 0; q < doc->c.count; q++) {
                json_t *e = doc->c.items[q];
                char *row = NULL;
                if (e && e->type == JSON_OBJECT) {
                    char fields[256] = "";
                    for (size_t z = 0; z < e->c.count; z++) {
                        if (z) strncat(fields, ",", sizeof fields - strlen(fields) - 1);
                        strncat(fields, e->c.keys[z], sizeof fields - strlen(fields) - 1);
                    }
                    json_t *val = json_obj_get(e, "models");
                    char *vt = val ? json_serialize(val) : NULL;
                    asprintf(&row, "%s=[%s]%s", doc->c.keys[q], fields, vt ? vt : "");
                    free(vt);
                }
                rows[q] = row;
            }
            int cmp(const void *a, const void *b) { return strcmp(*(const char *const *)a, *(const char *const *)b); }
            qsort(rows, doc->c.count, sizeof *rows, cmp);
            for (size_t q = 0; q < doc->c.count; q++) {
                if (q) fputc(';', ms);
                fputs(rows[q] ? rows[q] : "", ms);
                free((void *)rows[q]);
            }
            free(rows);
            json_free(doc);
        } else {
            fputs("UNPARSEABLE", ms);
            if (doc) json_free(doc);
        }
        if (ms) fclose(ms);
        WCUP_VALSTR((line && *line) ? line : "EMPTY");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(line);
        json_free(spec);
        remove(path);
        _rmdir(pd);
        _rmdir(home);
        WCUP_END("_endpoint_disk_cache_put");
    }
    return 0;
}
