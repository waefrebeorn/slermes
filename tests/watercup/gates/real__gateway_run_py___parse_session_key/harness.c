/* gate: _parse_session_key */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_parse_session_key_full(const char *session_key, char *platform_out, size_t platform_size, char *chat_type_out, size_t chat_type_size, char *chat_id_out, size_t chat_id_size, char *profile_out, size_t profile_size, char *thread_out, size_t thread_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_session_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char plat[128], ct[64], cid[256], prof[80], thr[256];
        int ok = gw_parse_session_key_full((json_obj_get(fx, "key") && json_obj_get(fx, "key")->type == JSON_STRING ? json_obj_get(fx, "key")->str_val : NULL), plat, sizeof(plat), ct, sizeof(ct), cid, sizeof(cid), prof, sizeof(prof), thr, sizeof(thr));
        char pack[1024];
        if (!ok) snprintf(pack, sizeof(pack), "none");
        else snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%s", plat, ct, cid, prof, thr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_session_key");
    }
    return 0;
}
