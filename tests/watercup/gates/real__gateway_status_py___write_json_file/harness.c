/* gate: _write_json_file */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_write_json_file");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *payload = json_obj_get(fx, "payload");
            char joined[256] = "";
            if (payload && payload->type == JSON_OBJECT)
                for (size_t i = 0; i < payload->c.count; i++) {
                    if (*joined) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                    strncat(joined, payload->c.keys[i], sizeof(joined) - strlen(joined) - 1);
                }
            snprintf(pack, sizeof(pack), "state.json|%s|None|,,:", joined);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_write_json_file");
    }
    return 0;
}
