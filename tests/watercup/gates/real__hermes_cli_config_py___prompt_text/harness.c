/* gate: real__hermes_cli_config_py___prompt_text -- JSON in, text out */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern char *config_py_prompt_text(const json_t *value);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_prompt_text");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        char *res = config_py_prompt_text(v);
        WCUP_VALSTR(res ? res : "NULL");
        free(res);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prompt_text");
    }
    return 0;
}
