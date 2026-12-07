/* gate: _gateway_stderr_formatter */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_active_profile_core(int raises, const char *name, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_gateway_stderr_formatter");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        snprintf(pack, sizeof(pack), "RedactingFormatter|%%(asctime)s %%(levelname)s %%(name)s: %%(message)s");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_stderr_formatter");
    }
    return 0;
}
