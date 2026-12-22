/* gate: _build_rename_summary
 * Wired harness: calls curator_build_rename_summary_json
 * (curator_ports.c) with fixture arrays passed through and
 * model_final as a string (absent -> ""). The previous harness
 * echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *curator_build_rename_summary_json(const json_t *before_names, const json_t *after_report,
                                               const json_t *tool_calls, const char *model_final);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_rename_summary");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mf = fx ? json_obj_get(fx, "model_final") : NULL;
        const char *model_final = (mf && mf->type == JSON_STRING && mf->str_val) ? mf->str_val : "";
        char *res = curator_build_rename_summary_json(
            fx ? json_obj_get(fx, "before_names") : NULL,
            fx ? json_obj_get(fx, "after_report") : NULL,
            fx ? json_obj_get(fx, "tool_calls") : NULL,
            model_final);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_rename_summary");
    }
    return 0;
}
