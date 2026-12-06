/* gate: _build_codex_gpt5_autoraise_notice
 *
 * The old harness called an int-returning stub that PRINTED a banner built from the raw argument, so it
 * could never agree with LIVE's returned string. This one calls the value function and compares the text.
 * Fixtures are (autoraise dict, context_length) pairs; context_length 0 exercises the static fallback.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *bcd_build_codex_gpt5_autoraise_notice(const char *autoraise_json, long context_length);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        if (!fx || fx->type != JSON_OBJECT) { fprintf(stderr, "bad fixture: %s\n", argv[i]); return 2; }
        json_t *ja = json_obj_get(fx, "autoraise");
        json_t *jc = json_obj_get(fx, "context_length");
        long ctx = (jc && jc->type == JSON_NUMBER) ? (long)jc->num_val : 0;
        char ajson[512] = "";
        if (ja) {
            json_t *m = json_obj_get(ja, "model"), *fr = json_obj_get(ja, "from"), *to = json_obj_get(ja, "to");
            snprintf(ajson, sizeof ajson, "{\"model\":%s%s%s,\"from\":%.6g,\"to\":%.6g}",
                     m && m->str_val ? "\"" : "", m && m->str_val ? m->str_val : "",
                     m && m->str_val ? "\"" : "", fr && fr->type == JSON_NUMBER ? fr->num_val : 0.0,
                     to && to->type == JSON_NUMBER ? to->num_val : 0.0);
        }
        WCUP_BEGIN("build_codex_gpt5_autoraise_notice");
        char *out = bcd_build_codex_gpt5_autoraise_notice(ajson, ctx);
        if (getenv("WCUP_DEBUG")) fprintf(stderr, "LINE=%s\n", out ? out : "<NULL>");
        WCUP_VALSTR(out ? out : "<NULL>");
        free(out);
        json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_codex_gpt5_autoraise_notice");
    }
    return 0;
}
