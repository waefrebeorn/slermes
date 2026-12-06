/* gate: real__hermes_cli_config_py___split_key_path -- pack JSON array dump */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *config_py_split_key_path(const char *key);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_split_key_path");
        json_t *res = config_py_split_key_path(argv[i]);
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_split_key_path");
    }
    return 0;
}
