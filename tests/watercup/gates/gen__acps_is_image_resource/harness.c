/* generated gate (rebuild): acps_is_image_resource  <- acp_adapter/content.py::_is_image_resource
 * C prototype: int acps_is_image_resource(const char *mime_type) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern int acps_is_image_resource(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("acps_is_image_resource");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        int r = acps_is_image_resource(arg);
        WCUP_VALSTR((r) ? "true" : "false");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("acps_is_image_resource");
    }
    return 0;
}
