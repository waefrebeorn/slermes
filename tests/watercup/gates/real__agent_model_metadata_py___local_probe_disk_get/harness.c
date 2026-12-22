/* gate: real__agent_model_metadata_py___local_probe_disk_get
 *
 * Fixture: {"entries":[{"key":"kind:key","age":<secs>,"value":<json>}], "kind":..., "key":...}
 * The harness builds the memo file with ts = now - age (so the TTL boundary is testable without
 * waiting), sets HERMES_HOME, and prints the returned value as JSON or NONE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern char *mm_local_probe_disk_get(const char *kind, const char *key);
extern char *mm_local_probe_disk_cache_path(void);

static void build_memo(const char *path, json_t *entries) {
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
        fputs("usage: harness _local_probe_disk_get <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_local_probe_disk_get");
        json_t *spec = json_parse(argv[i], NULL);
        const char *kind = spec ? json_get_str(spec, "kind", "") : "";
        const char *key = spec ? json_get_str(spec, "key", "") : "";
        char home[512];
        snprintf(home, sizeof home, "%s/wc_pg_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        _mkdir(home);
        char cache_dir[600];
        snprintf(cache_dir, sizeof cache_dir, "%s/cache", home);
        _mkdir(cache_dir);
        setenv("HERMES_HOME", home, 1);
        char *path = mm_local_probe_disk_cache_path();
        build_memo(path, spec ? json_obj_get(spec, "entries") : NULL);
        char *got = mm_local_probe_disk_get(kind, key);
        WCUP_VALSTR(got ? got : "NONE");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(got);
        free(path);
        json_free(spec);
        remove(path);
        _rmdir(cache_dir);
        _rmdir(home);
        WCUP_END("_local_probe_disk_get");
    }
    return 0;
}
