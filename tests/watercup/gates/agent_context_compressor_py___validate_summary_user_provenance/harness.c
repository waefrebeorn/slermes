/* gate: agent_context_compressor_py___validate_summary_user_provenance
 * Wired harness (was a traced copy calling the tab-packed
 * ctxc_u_* fragment). Calls cc_validate_summary_user_provenance;
 * renders "ok" (return 0) or "raise" (return 1 = Python
 * RuntimeError arm). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cc_validate_summary_user_provenance(const char *summary,
                                               int has_user_turn);

static void run_one(const char *arg) {
    WCUP_BEGIN("cc_validate_summary_user_provenance");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *tv = fx ? json_obj_get(fx, "summary") : NULL;
    const char *text = (tv && tv->type == JSON_STRING) ? tv->str_val : "";
    const json_t *hv = fx ? json_obj_get(fx, "has_user_turn") : NULL;
    int has_user = (hv && hv->type == JSON_BOOL && hv->bool_val) ? 1 : 0;
    int r = cc_validate_summary_user_provenance(text, has_user);
    WCUP_VALSTR(r ? "raise" : "ok");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cc_validate_summary_user_provenance");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cc_validate_summary_user_provenance <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
