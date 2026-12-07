/* gate: _consume_prompt_response */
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
        WCUP_BEGIN("_consume_prompt_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *pr = json_obj_get(fx, "prompt_response");
            int out = 0;
            if (pr && pr->type == JSON_OBJECT) {
                json_t *pidv = json_obj_get(pr, "prompt_id");
                json_t *oidv = json_obj_get(pr, "option_id");
                const char *pid = (pidv && pidv->type == JSON_STRING) ? pidv->str_val : "";
                const char *oid = (oidv && oidv->type == JSON_STRING) ? oidv->str_val : "";
                if (pid && *pid && oid && *oid) out = 1;
            }
            snprintf(pack, sizeof(pack), "%d", out);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_consume_prompt_response");
    }
    return 0;
}
