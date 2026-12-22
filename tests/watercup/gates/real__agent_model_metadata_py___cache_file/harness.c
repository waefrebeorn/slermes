/* gate: real__agent_model_metadata_py___cache_file
 *
 * Fixture: {"home":"<path>", "name":"<file>"}. HERMES_HOME is set from the fixture, so the cup
 * measures the JOIN only. A home of "/" must give "/cache/x", not "//cache/x".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *mm_cache_file(const char *name);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _cache_file <{\"home\":..,\"name\":..}>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cache_file");
        json_t *spec = json_parse(argv[i], NULL);
        const char *home = spec ? json_get_str(spec, "home", "") : "";
        const char *name = spec ? json_get_str(spec, "name", "") : "";
        setenv("HERMES_HOME", home, 1);
        char *path = mm_cache_file(name);
        WCUP_VALSTR(path ? path : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(path);
        json_free(spec);
        WCUP_END("_cache_file");
    }
    return 0;
}
