/* gate: real__agent_model_metadata_py___get_model_metadata_cache_path  (HERMES_HOME from fixture) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *mm_get_model_metadata_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: <{\"home\":..}>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_model_metadata_cache_path");
        json_t *spec = json_parse(argv[i], NULL);
        setenv("HERMES_HOME", spec ? json_get_str(spec, "home", "") : "", 1);
        char *path = mm_get_model_metadata_cache_path();
        WCUP_VALSTR(path ? path : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(path);
        json_free(spec);
        WCUP_END("_get_model_metadata_cache_path");
    }
    return 0;
}
