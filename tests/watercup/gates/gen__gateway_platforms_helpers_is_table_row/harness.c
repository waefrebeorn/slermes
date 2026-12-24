/* generated gate (rebuild): gateway_platforms_helpers_is_table_row  <- gateway/platforms/helpers.py::is_table_row
 * C prototype: bool gateway_platforms_helpers_is_table_row(const char *line) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern bool gateway_platforms_helpers_is_table_row(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gateway_platforms_helpers_is_table_row");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        bool r = gateway_platforms_helpers_is_table_row(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("gateway_platforms_helpers_is_table_row");
    }
    return 0;
}
