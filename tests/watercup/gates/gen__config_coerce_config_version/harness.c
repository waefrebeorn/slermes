/* generated gate (rebuild): config_coerce_config_version  <- hermes_cli/config_version_stamp.py::_coerce_config_version
 * C prototype: int config_coerce_config_version(const char *value) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern int config_coerce_config_version(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("config_coerce_config_version");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        int r = config_coerce_config_version(arg);
        WCUP_VALINT((long)r);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("config_coerce_config_version");
    }
    return 0;
}
