/* gate: real__agent_model_metadata_py___endpoint_disk_cache_get
 *
 * Fixture: {"entries":[{"key","age","models":<json>}], "normalized":"..."}.
 * Memo built with at = now - age, so the 300s boundary is testable without waiting. Prints the
 * models as JSON, or NONE. A non-dict "models" must read as a MISS, not be handed on.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern json_t *mm_endpoint_disk_cache_get(const char *normalized);
extern char *mm_get_endpoint_metadata_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _endpoint_disk_cache_get <fixture-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_endpoint_disk_cache_get");
        json_t *spec = json_parse(argv[i], NULL);
        char home[512];
        snprintf(home, sizeof home, "%s/wc_eg_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        _mkdir(home);
        char cd[600];
        snprintf(cd, sizeof cd, "%s/cache", home);
        _mkdir(cd);
        setenv("HERMES_HOME", home, 1);

        double now = (double)time(NULL);
        json_t *doc = json_object();
        json_t *es = spec ? json_obj_get(spec, "entries") : NULL;
        for (size_t q = 0; es && q < es->c.count; q++) {
            json_t *e = es->c.items[q];
            json_t *entry = json_object();
            json_t *m = json_obj_get(e, "models");
            json_set(entry, "at", json_number(now - json_get_num(e, "age", 0)));
            json_set(entry, "models", m ? json_copy(m) : json_null());
            json_set(doc, json_get_str(e, "key", ""), entry);
        }
        char *text = json_serialize(doc);
        char *path = mm_get_endpoint_metadata_cache_path();
        FILE *f = path ? fopen(path, "wb") : NULL;
        if (f) { if (text) fputs(text, f); fclose(f); }
        free(text);
        json_free(doc);

        json_t *models = mm_endpoint_disk_cache_get(spec ? json_get_str(spec, "normalized", "") : "");
        char *out = models ? json_serialize(models) : NULL;
        WCUP_VALSTR(out ? out : "NONE");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(out);
        if (models) json_free(models);
        free(path);
        json_free(spec);
        remove(path);
        _rmdir(cd);
        _rmdir(home);
        WCUP_END("_endpoint_disk_cache_get");
    }
    return 0;
}
