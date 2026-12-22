/* gate: _kind_for_command
 * Wired harness: calls verify_kind_for_command
 * (verification_evidence.c) with the fixture canonical string
 * (absent/null/non-string -> "", like the twin's `or ""`).
 * The previous harness echoed the fixture expected field.
 * Renders the Python kind string.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "verification_evidence.h"
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_kind_for_command");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *cv = fx ? json_obj_get(fx, "canonical") : NULL;
        const char *canonical = (cv && cv->type == JSON_STRING && cv->str_val) ? cv->str_val : "";
        verify_kind_t k = verify_kind_for_command(canonical);
        const char *ks = "test";
        switch (k) {
            case VERIFY_KIND_LINT: ks = "lint"; break;
            case VERIFY_KIND_TYPECHECK: ks = "typecheck"; break;
            case VERIFY_KIND_BUILD: ks = "build"; break;
            case VERIFY_KIND_FORMAT: ks = "format"; break;
            case VERIFY_KIND_CHECK: ks = "check"; break;
            case VERIFY_KIND_AD_HOC: ks = "ad_hoc"; break;
            default: ks = "test"; break;
        }
        WCUP_VALSTR(ks);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_kind_for_command");
    }
    return 0;
}
