/* gate: query_terms — real C port sh_query_terms_json (was GAP sentinel). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *sh_query_terms_json(const char *s);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("query_terms");
        char *r = sh_query_terms_json(argv[i]);
        WCUP_VALSTR(r ? r : "[]");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        free(r);
        WCUP_END("query_terms");
    }
    return 0;
}
