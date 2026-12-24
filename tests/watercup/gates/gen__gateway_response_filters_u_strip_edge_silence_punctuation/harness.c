/* generated gate (rebuild): gateway_response_filters_u_strip_edge_silence_punctuation  <- gateway/response_filters.py::_strip_edge_silence_punctuation
 * C prototype: const char * gateway_response_filters_u_strip_edge_silence_punctuation(const char *arg) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
extern const char * gateway_response_filters_u_strip_edge_silence_punctuation(const char *a0);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gateway_response_filters_u_strip_edge_silence_punctuation");
        char inbuf[512]; strncpy(inbuf, argv[i], sizeof inbuf - 1); inbuf[sizeof inbuf - 1] = 0;
        char *arg = NULL;
        size_t L = strlen(inbuf);
        if (L >= 2 && inbuf[0] == '"') { memmove(inbuf, inbuf + 1, L); inbuf[L-2] = 0; }  /* strip quotes */
        arg = inbuf;
        const char * r = gateway_response_filters_u_strip_edge_silence_punctuation(arg);
        WCUP_VALSTR(r ? r : "null");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);

        WCUP_END("gateway_response_filters_u_strip_edge_silence_punctuation");
    }
    return 0;
}
