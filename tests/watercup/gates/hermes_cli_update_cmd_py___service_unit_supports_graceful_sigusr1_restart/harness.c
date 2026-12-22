/* gate: _service_unit_supports_graceful_sigusr1_restart
 * Wired harness: calls service_unit_supports_graceful_sigusr1_restart
 * (update_cmd_gaps.c) with the fixture unit string. The previous
 * harness echoed the fixture expected field. A missing/non-string
 * unit renders exc:AttributeError, mirroring Python's .startswith
 * on a non-str (the == arm is False for every non-string).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int service_unit_supports_graceful_sigusr1_restart(const char *unit);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_service_unit_supports_graceful_sigusr1_restart");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *uv = fx ? json_obj_get(fx, "unit") : NULL;
        char pack[128];
        if (!uv || uv->type != JSON_STRING) {
            snprintf(pack, sizeof(pack), "exc:AttributeError");
        } else {
            int r = service_unit_supports_graceful_sigusr1_restart(uv->str_val ? uv->str_val : "");
            snprintf(pack, sizeof(pack), "%s", r ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_service_unit_supports_graceful_sigusr1_restart");
    }
    return 0;
}
