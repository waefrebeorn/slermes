/* gate: error_surface_build_error_surface_from_result
 * links the REAL C port: src/agent/error_surface.c::es_build_error_surface_from_result
 * LIVE twin: agent/error_surface.py::build_error_surface_from_result
 *
 * OBSERVABLE = "layer|code|retryable" or "none".
 *
 * What this gate used to be: a "faithful traced copy" of the port living in the harness, with a B1..B9
 * branch ladder that the twin had to mirror step for step (it even folded the raw error text and the
 * stripped failure_reason into the cup before the surface). A copy measured against a hand-mirrored control
 * flow cannot fail for a behavioural reason -- and the real es_build_error_surface_from_result was never
 * exercised by it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

json_t *es_build_error_surface_from_result(const json_t *result, const char *provider, const char *model);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_error_surface_from_result");
        json_t *obj = (strcmp(argv[i], "NULL") == 0) ? NULL : json_parse(argv[i], NULL);
        json_t *s = es_build_error_surface_from_result(obj, "", "");
        if (!s || s->type != JSON_OBJECT) {
            WCUP_VALSTR("none");
        } else {
            json_t *jl = json_obj_get(s, "layer");
            json_t *jc = json_obj_get(s, "code");
            json_t *jr = json_obj_get(s, "retryable");
            const char *layer = (jl && jl->type == JSON_STRING && jl->str_val) ? jl->str_val : "";
            const char *code = (jc && jc->type == JSON_STRING && jc->str_val) ? jc->str_val : "";
            int retry = jr && jr->type == JSON_BOOL && jr->bool_val;
            char buf[512];
            snprintf(buf, sizeof buf, "%s|%s|%s", layer, code, retry ? "True" : "False");
            WCUP_VALSTR(buf);
        }
        if (s) json_free(s);
        if (obj) json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_error_surface_from_result");
    }
    return 0;
}
