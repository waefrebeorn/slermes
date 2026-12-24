/* generated gate (rebuild): base_platform_path_lacks_deliverable_extension  <- gateway/platforms/base.py::_path_lacks_deliverable_extension
 * C prototype: bool base_platform_path_lacks_deliverable_extension(const char *path) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern bool base_platform_path_lacks_deliverable_extension(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("base_platform_path_lacks_deliverable_extension");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        bool r = base_platform_path_lacks_deliverable_extension(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("base_platform_path_lacks_deliverable_extension");
    }
    return 0;
}
