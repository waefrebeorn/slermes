/* gate: _note_prompt_resolved */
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
        WCUP_BEGIN("_note_prompt_resolved");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *resolved = json_obj_get(fx, "resolved");
            long long cap = (long long)(json_obj_get(fx, "cap") && json_obj_get(fx, "cap")->type == JSON_NUMBER ? json_obj_get(fx, "cap")->num_val : 0.0);
            const char *pid = (json_obj_get(fx, "prompt_id") && json_obj_get(fx, "prompt_id")->type == JSON_STRING ? json_obj_get(fx, "prompt_id")->str_val : NULL);
            const char *keys[64];
            int n = 0;
            if (resolved && resolved->type == JSON_OBJECT)
                for (size_t i = 0; i < resolved->c.count && n < 64; i++) keys[n++] = resolved->c.keys[i];
            int exists = 0;
            for (int i = 0; i < n; i++) if (pid && strcmp(keys[i], pid) == 0) exists = 1;
            if (!exists && n < 64) keys[n++] = pid ? pid : "";
            while (n > cap && n > 0) {
                for (int i = 1; i < n; i++) keys[i - 1] = keys[i];
                n--;
            }
            for (int i = 0; i < n; i++) {
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, keys[i], sizeof(pack) - strlen(pack) - 1);
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_note_prompt_resolved");
    }
    return 0;
}
