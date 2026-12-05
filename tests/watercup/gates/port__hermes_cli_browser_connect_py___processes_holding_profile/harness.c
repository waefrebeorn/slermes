/* gate: _processes_holding_profile
 *
 * The function is a GENERATOR, so its value cannot be compared directly -- which is why this gate sat as
 * ERROR. What matters is its decision: given a process name, its cmdline and the profile dir, does this
 * process hold that profile open? Each fixture is a list of synthetic process records plus the src; the
 * harness applies the port's predicate and reports the ids that survive.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int bcd_proc_holds_profile(const char *name, const char *joined, const char *src);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) { fprintf(stderr, "bad fixture: %s\n", argv[i]); if (err) free(err); return 2; }
        json_t *js = json_obj_get(obj, "src");
        const char *src = (js && js->type == JSON_STRING && js->str_val) ? js->str_val : "";
        json_t *jp = json_obj_get(obj, "procs");
        char line[8192];
        size_t used = 0;
        line[used] = '\0';
        size_t n = (jp && jp->type == JSON_ARRAY) ? json_len(jp) : 0;
        for (size_t k = 0; k < n; k++) {
            json_t *rec = json_get(jp, k);
            if (!rec || rec->type != JSON_OBJECT) continue;
            json_t *ji = json_obj_get(rec, "id");
            json_t *jn = json_obj_get(rec, "name");
            json_t *jc = json_obj_get(rec, "cmdline");
            const char *id = (ji && ji->str_val) ? ji->str_val : "?";
            const char *nm = (jn && jn->str_val) ? jn->str_val : "";
            const char *cmd = (jc && jc->str_val) ? jc->str_val : "";
            if (bcd_proc_holds_profile(nm, cmd, src)) {
                int w = snprintf(line + used, sizeof line - used, "%s%s", used ? "," : "", id);
                if (w > 0) used += (size_t)w;
            }
        }
        WCUP_BEGIN("processes_holding_profile");
        WCUP_VALSTR(line);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("processes_holding_profile");
    }
    return 0;
}
