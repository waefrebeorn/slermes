/* gate: real__tools_approval_py___hardline_rm_path
 * Fixture is a JSON object: path_alt and an optional tail (the reference has a default).
 * Calls the two-argument port; the pattern text is built from byte arrays because the pattern
 * itself carries backslashes and both quote characters. */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *_hardline_rm_path(const char *path_alt, const char *tail);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *alt = "";
        const char *tail = NULL;
        if (fx && fx->type == JSON_OBJECT) {
            const json_t *a = json_obj_get(fx, "path_alt");
            const json_t *t = json_obj_get(fx, "tail");
            if (a && a->type == JSON_STRING && a->str_val) alt = a->str_val;
            if (t && t->type == JSON_STRING && t->str_val) tail = t->str_val;
        } else if (fx && fx->type == JSON_STRING && fx->str_val) {
            alt = fx->str_val;
        }
        WCUP_BEGIN("_hardline_rm_path");
        char *r = _hardline_rm_path(alt, tail);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_hardline_rm_path");
        if (fx) json_free(fx);
        free(err);
    }
    return 0;
}
