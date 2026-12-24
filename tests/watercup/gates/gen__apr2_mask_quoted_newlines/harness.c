/* generated gate (rebuild): apr2_mask_quoted_newlines  <- approval/detection/quoted_newlines.py::_mask_quoted_newlines
 * C prototype: char * apr2_mask_quoted_newlines(const char *command) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern char * apr2_mask_quoted_newlines(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("apr2_mask_quoted_newlines");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        char * r = apr2_mask_quoted_newlines(arg);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("apr2_mask_quoted_newlines");
    }
    return 0;
}
