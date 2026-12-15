/* gate: input_sanitize_collapse_repeated_input_artifacts
 * links the REAL C port: src/hermes_cli/port_input_sanitize.c::input_sanitize_collapse_repeated_input_artifacts
 * (the linked one -- src/hermes_cli/input_sanitize.c defines the same symbol but is excluded from the build)
 * LIVE twin: hermes_cli/input_sanitize.py::collapse_repeated_input_artifacts
 *
 * OBSERVABLE = the returned text as a JSON string.
 *
 * What this gate used to be: c_fn "collapse" (no such symbol), a harness with its own traced copy and a
 * B-ladder the twin had to mirror, and the corpus hello/world/''/test123/NULL -- none of which contains the
 * "~[[e" desktop-paste artifact the function exists to trim, so the trimming path never ran.
 *
 * Fixtures are JSON objects {"text": ..., "min": N} so min_repeats is exercised explicitly, including 0 (where
 * the reference's `repeat_count < min_repeats` is false for every count and a single artifact IS trimmed).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *input_sanitize_collapse_repeated_input_artifacts(const char *text, int min_repeats);
char *json_dumps_default(const json_t *n);
void json_free(json_t *n);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <json-object-fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("collapse_repeated_input_artifacts");
        json_t *obj = json_parse(argv[i], NULL);
        if (!obj || obj->type != JSON_OBJECT) { fprintf(stderr, "bad fixture: %s\n", argv[i]); return 2; }
        json_t *jt = json_obj_get(obj, "text");
        json_t *jm = json_obj_get(obj, "min");
        const char *text = (jt && jt->type == JSON_STRING && jt->str_val) ? jt->str_val : "";
        int minr = (jm && jm->type == JSON_NUMBER) ? (int)jm->num_val : 4;
        char *out = input_sanitize_collapse_repeated_input_artifacts(text, minr);
        json_t *s = json_string(out ? out : "");
        char *js = json_dumps_default(s);
        WCUP_VALSTR(js ? js : "\"\"");
        if (js) free(js);
        json_free(s);
        if (out) free(out);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("collapse_repeated_input_artifacts");
    }
    return 0;
}
