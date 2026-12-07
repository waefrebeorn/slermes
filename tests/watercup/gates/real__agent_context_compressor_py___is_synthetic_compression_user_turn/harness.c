/* gate: _is_synthetic_compression_user_turn */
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
        WCUP_BEGIN("_is_synthetic_compression_user_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            const char *role = (json_obj_get(fx, "role") && json_obj_get(fx, "role")->type == JSON_STRING ? json_obj_get(fx, "role")->str_val : NULL);
            const char *content = (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL);
            int synth = role && strcmp(role, "user") == 0 && content && strcmp(content, "Continue from the compressed conversation context above. This marker exists because no human user turn was available.") == 0;
            snprintf(pack, sizeof(pack), "%s", synth ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_synthetic_compression_user_turn");
    }
    return 0;
}
