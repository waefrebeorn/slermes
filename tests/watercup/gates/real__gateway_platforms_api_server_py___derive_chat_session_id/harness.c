/* gate: _derive_chat_session_id */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_derive_core(const char *system_prompt, const char *first_user, const char *profile, int names_launch, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_derive_chat_session_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ds[256];
        gw_apis_derive_core((json_obj_get(fx, "system_prompt") && json_obj_get(fx, "system_prompt")->type == JSON_STRING ? json_obj_get(fx, "system_prompt")->str_val : NULL), (json_obj_get(fx, "first_user") && json_obj_get(fx, "first_user")->type == JSON_STRING ? json_obj_get(fx, "first_user")->str_val : NULL), (json_obj_get(fx, "profile") && json_obj_get(fx, "profile")->type == JSON_STRING ? json_obj_get(fx, "profile")->str_val : NULL), (json_obj_get(fx, "names_launch") && json_obj_get(fx, "names_launch")->type == JSON_BOOL && json_obj_get(fx, "names_launch")->bool_val ? 1 : 0), ds, sizeof(ds));
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", ds);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_derive_chat_session_id");
    }
    return 0;
}
