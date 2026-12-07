/* gate: _platform_has_bot_credential */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_bot_credential_core(int is_whatsapp, int creds_exists, int in_token_names, int token_nonblank, int api_key_nonblank);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_platform_has_bot_credential");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int tok_nb = 0, ak_nb = 0;
        {
            json_t *tv = json_obj_get(fx, "token");
            if (tv && tv->type == JSON_STRING && tv->str_val) {
                for (const char *q = tv->str_val; *q; q++)
                    if (!isspace((unsigned char)*q)) tok_nb = 1;
            }
            json_t *av = json_obj_get(fx, "api_key");
            if (av && av->type == JSON_STRING && av->str_val) {
                for (const char *q = av->str_val; *q; q++)
                    if (!isspace((unsigned char)*q)) ak_nb = 1;
            }
        }
        int r = gw_bot_credential_core((json_obj_get(fx, "is_whatsapp") && json_obj_get(fx, "is_whatsapp")->type == JSON_BOOL && json_obj_get(fx, "is_whatsapp")->bool_val ? 1 : 0), (json_obj_get(fx, "creds") && json_obj_get(fx, "creds")->type == JSON_BOOL && json_obj_get(fx, "creds")->bool_val ? 1 : 0), (json_obj_get(fx, "in_token") && json_obj_get(fx, "in_token")->type == JSON_BOOL && json_obj_get(fx, "in_token")->bool_val ? 1 : 0), tok_nb, ak_nb);
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_platform_has_bot_credential");
    }
    return 0;
}
