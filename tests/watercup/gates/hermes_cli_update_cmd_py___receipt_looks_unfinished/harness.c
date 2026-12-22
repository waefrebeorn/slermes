/* gate: _receipt_looks_unfinished
 * Wired harness: calls ucf_receipt_looks_unfinished
 * (update_cmd_fleet.c) with the fixture receipt node (absent
 * -> NULL, Python None). The previous harness echoed the
 * fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int ucf_receipt_looks_unfinished(const json_t *receipt, const char **exc_type);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_receipt_looks_unfinished");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *exc = NULL;
        int r = ucf_receipt_looks_unfinished(fx ? json_obj_get(fx, "receipt") : NULL, &exc);
        char pack[128];
        if (r < 0)
            snprintf(pack, sizeof(pack), "exc:%s", exc ? exc : "AttributeError");
        else
            snprintf(pack, sizeof(pack), "%s", r ? "True" : "False");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_receipt_looks_unfinished");
    }
    return 0;
}
