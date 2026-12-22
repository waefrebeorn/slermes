/* gate: _receipt_reports_stale_runtime
 * Wired harness: calls ucf_receipt_reports_stale_runtime
 * (update_cmd_fleet.c) with fixture receipt/expected_sha and
 * the current_sha seam node (absent -> "sha-new", mirroring
 * the twin's stubbed _current_checkout_sha). The previous
 * harness echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int ucf_receipt_reports_stale_runtime(const json_t *receipt, const json_t *expected_arg,
                                             const json_t *current_sha, const char **exc_type);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_receipt_reports_stale_runtime");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cur_owned = NULL;
        const json_t *cur = fx ? json_obj_get(fx, "current_sha") : NULL;
        bool has_cur = false;
        if (fx && fx->type == JSON_OBJECT) {
            for (size_t k = 0; k < fx->c.count; k++)
                if (strcmp(fx->c.keys[k], "current_sha") == 0) has_cur = true;
        }
        if (!has_cur) {
            cur_owned = json_string("sha-new");
            cur = cur_owned;
        }
        const char *exc = NULL;
        int r = ucf_receipt_reports_stale_runtime(
            fx ? json_obj_get(fx, "receipt") : NULL,
            fx ? json_obj_get(fx, "expected_sha") : NULL,
            cur, &exc);
        char pack[128];
        if (r < 0)
            snprintf(pack, sizeof(pack), "exc:%s", exc ? exc : "TypeError");
        else
            snprintf(pack, sizeof(pack), "%s", r ? "True" : "False");
        WCUP_VALSTR(pack);
        if (cur_owned) json_free(cur_owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_receipt_reports_stale_runtime");
    }
    return 0;
}
