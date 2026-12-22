/* gate: real__agent_context_pin_py__warn_once_on_pin_disagreement
 *
 * Fixture: {"calls":[{"model","base_url","pin":N,"pin_kind":"int"}], "disk":{model:{"context_length":N}} | null}
 * Cup: one 1/0 per call, then ";n=<warned keys>" -- the sequence proves the ONCE, the count proves the
 * key really is (model, pin).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "noc_w6_contextpin_633375.h"

extern char *mm_get_model_metadata_cache_path(void);

static void mkpath_of(const char *path) {
    char dir[1024];
    snprintf(dir, sizeof dir, "%s", path);
    for (char *q = dir + 1; *q; q++) {
        if (*q == '/' || *q == '\\') { char s = *q; *q = '\0'; mkdir(dir, 0777); *q = s; }
    }
    mkdir(dir, 0777);   /* the leaf itself: without it the savers' fopen fails silently */
}

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness warn_once_on_pin_disagreement <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("warn_once_on_pin_disagreement");
        json_t *spec = json_parse(argv[i], NULL);
        char cwd[512] = ".", home[600];
        getcwd(cwd, sizeof cwd);
        snprintf(home, sizeof home, "%s\\wc_wop_%d", cwd, i);
        setenv("HERMES_HOME", home, 1);
        mkpath_of(home);

        json_t *disk = spec ? json_obj_get(spec, "disk") : NULL;
        if (disk && disk->type == JSON_OBJECT) {
            char *path = mm_get_model_metadata_cache_path();
            if (path) {
                mkpath_of(path);
                char *txt = json_dumps(disk, 0);
                if (txt) { FILE *f = fopen(path, "wb"); if (f) { fputs(txt, f); fclose(f); } free(txt); }
                free(path);
            }
        }

        w6_contextpin_633375_warned_pins_clear();
        char seq[128] = "";
        json_t *calls = spec ? json_obj_get(spec, "calls") : NULL;
        for (size_t q = 0; calls && calls->type == JSON_ARRAY && q < calls->c.count; q++) {
            json_t *e = calls->c.items[q];
            char pinbuf[32];
            snprintf(pinbuf, sizeof pinbuf, "%.0f", json_get_num(e, "pin", 0));
            const char *k = json_get_str(e, "pin_kind", "int");
            int kind = !strcmp(k, "bool") ? W6_CP_BOOL : !strcmp(k, "float") ? W6_CP_FLOAT
                     : !strcmp(k, "str") ? W6_CP_STR : !strcmp(k, "none") ? W6_CP_NONE : W6_CP_INT;
            int fired = w6_contextpin_633375_warn_once_on_pin_disagreement(
                json_get_str(e, "model", ""), json_get_str(e, "base_url", ""), kind, pinbuf);
            strncat(seq, fired ? "1" : "0", sizeof seq - strlen(seq) - 1);
        }
        char buf[160];
        snprintf(buf, sizeof buf, "%s;n=%zu", seq, w6_contextpin_633375_warned_pins_size());
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", buf);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        w6_contextpin_633375_warned_pins_clear();
        json_free(spec);
        WCUP_END("warn_once_on_pin_disagreement");
    }
    return 0;
}
