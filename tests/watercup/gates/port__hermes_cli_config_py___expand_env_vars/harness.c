/* gate: port__hermes_cli_config_py___expand_env_vars
 * Fixtures are JSON values; WC_TVAR=tval set both sides. Pack dump. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *config_py_expand_env_vars(const json_t *obj);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("WC_TVAR", "tval", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_expand_env_vars");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        json_t *res = v ? config_py_expand_env_vars(v) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_expand_env_vars");
    }
    return 0;
}
