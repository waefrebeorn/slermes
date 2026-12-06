/* gate: port__hermes_cli_config_py___items_by_unique_name
 *
 * Fixtures are JSON values; pack dump(indexed) or "none".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_py_items_by_unique_name(const json_t *items);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _items_by_unique_name <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_items_by_unique_name");
        char *err = NULL;
        json_t *v = json_parse(argv[i], &err);
        json_t *res = v ? config_py_items_by_unique_name(v) : NULL;
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "none");
        free(dump);
        if (res) json_free(res);
        if (v) json_free(v);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_items_by_unique_name");
    }
    return 0;
}
