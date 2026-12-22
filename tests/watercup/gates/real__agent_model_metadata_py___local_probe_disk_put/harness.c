/* gate: real__agent_model_metadata_py___local_probe_disk_put
 *
 * Fixture: {"entries":[{"key","age","value"}], "raw_file": "<json>" (optional),
 *           "kind","key","value":<json>}.
 * The harness builds the memo (or writes raw_file verbatim), calls the port, then prints what
 * is on disk: surviving keys sorted, each as key=[<fields in FILE ORDER>] and the value. The ts
 * VALUE is never compared (it is a wall clock); its PRESENCE, its type and the field order are.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern void mm_local_probe_disk_put(const char *kind, const char *key, const char *value_json);
extern char *mm_local_probe_disk_cache_path(void);

static void build_memo(const char *path, json_t *entries, const char *raw) {
    if (raw && *raw) {
        FILE *f = fopen(path, "wb");
        if (f) { fputs(raw, f); fclose(f); }
        return;
    }
    double now = (double)time(NULL);
    json_t *doc = json_object();
    for (size_t i = 0; entries && i < entries->c.count; i++) {
        json_t *e = entries->c.items[i];
        json_t *entry = json_object();
        json_t *v = json_obj_get(e, "value");
        json_set(entry, "value", v ? json_copy(v) : json_null());
        json_set(entry, "ts", json_number(now - json_get_num(e, "age", 0)));
        json_set(doc, json_get_str(e, "key", ""), entry);
    }
    char *text = json_serialize(doc);
    FILE *f = fopen(path, "wb");
    if (f) { if (text) fputs(text, f); fclose(f); }
    free(text);
    json_free(doc);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _local_probe_disk_put <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_local_probe_disk_put");
        json_t *spec = json_parse(argv[i], NULL);
        const char *kind = spec ? json_get_str(spec, "kind", "") : "";
        const char *key = spec ? json_get_str(spec, "key", "") : "";
        const char *raw = spec ? json_get_str(spec, "raw_file", "") : "";
        char home[512];
        snprintf(home, sizeof home, "%s/wc_pp_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        _mkdir(home);
        char cache_dir[600];
        snprintf(cache_dir, sizeof cache_dir, "%s/cache", home);
        _mkdir(cache_dir);
        setenv("HERMES_HOME", home, 1);
        char *path = mm_local_probe_disk_cache_path();
        build_memo(path, spec ? json_obj_get(spec, "entries") : NULL, raw);

        json_t *v = spec ? json_obj_get(spec, "value") : NULL;
        char *vtext = v ? json_serialize(v) : NULL;
        mm_local_probe_disk_put(kind, key, vtext ? vtext : "null");
        free(vtext);

        /* dump what is on disk */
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
                    json_t *val = json_obj_get(e, "value");
                    char *vt = val ? json_serialize(val) : NULL;
                    asprintf(&row, "%s=[%s]%s", doc->c.keys[q], fields, vt ? vt : "");
                    free(vt);
                } else if (e) {
                    char *et = json_serialize(e);
                    asprintf(&row, "%s=<%s>", doc->c.keys[q], et ? et : "");
                    free(et);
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
        _rmdir(cache_dir);
        _rmdir(home);
        WCUP_END("_local_probe_disk_put");
    }
    return 0;
}
