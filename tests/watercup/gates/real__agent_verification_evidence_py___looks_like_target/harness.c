/* gate: _looks_like_target
 * Wired harness: calls verify_looks_like_target
 * (verification_evidence.c) with the fixture arg string
 * (absent/null/non-string -> "", like the twin's `or ""`).
 * The previous harness echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool verify_looks_like_target(const char *arg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_looks_like_target");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *av = fx ? json_obj_get(fx, "arg") : NULL;
        const char *arg = (av && av->type == JSON_STRING && av->str_val) ? av->str_val : "";
        char pack[64];
        snprintf(pack, sizeof(pack), "%s", verify_looks_like_target(arg) ? "True" : "False");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_target");
    }
    return 0;
}
