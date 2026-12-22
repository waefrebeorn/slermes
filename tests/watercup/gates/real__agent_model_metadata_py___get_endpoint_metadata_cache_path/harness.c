/* gate: mm_get_endpoint_metadata_cache_path — no arguments, only HERMES_HOME from the fixture.
 * Fixture: {"home":"<path>"}. Measures WHICH FILE the memo lives in, which is invisible to any
 * test that only exercises the reader and writer against each other.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *mm_get_endpoint_metadata_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness mm_get_endpoint_metadata_cache_path <{\"home\":..}>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_get_endpoint_metadata_cache_path");
        json_t *spec = json_parse(argv[i], NULL);
        const char *home = spec ? json_get_str(spec, "home", "") : "";
        setenv("HERMES_HOME", home, 1);
        char *path = mm_get_endpoint_metadata_cache_path();
        WCUP_VALSTR(path ? path : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(path);
        json_free(spec);
        WCUP_END("_get_endpoint_metadata_cache_path");
    }
    return 0;
}
