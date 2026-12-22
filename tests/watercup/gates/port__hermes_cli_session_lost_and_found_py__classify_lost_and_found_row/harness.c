/* gate: port__hermes_cli_session_lost_and_found_py__classify_lost_and_found_row — traced copy of laf_classify_row (charptr_simple) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"


extern char * laf_classify_row(int nfield, const char *cells_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s laf_classify_row <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("laf_classify_row");
        /* Fixture {"n": nfield, "cells": [...]} mirroring the twin. */
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *nv = fx ? json_obj_get(fx, "n") : NULL;
        int nfield = nv ? (int)json_number_value(nv) : 0;
        json_t *cells = fx ? json_obj_get(fx, "cells") : NULL;
        char *cells_json = cells ? json_dumps(cells, 0) : strdup("[]");
        char *result = laf_classify_row(nfield, cells_json);
        WCUP_VALSTR(result && strcmp(result, "null") != 0 ? result : "");
        free(result);
        free(cells_json);
        free(err);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("laf_classify_row");
    }
    return 0;
}
