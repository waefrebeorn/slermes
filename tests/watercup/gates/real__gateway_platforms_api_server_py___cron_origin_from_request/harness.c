/* gate: _cron_origin_from_request */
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
        WCUP_BEGIN("_cron_origin_from_request");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            static const char *keys[6] = {"remote", "peer_ip", "forwarded_for", "real_ip", "user_agent", "peer_principal"};
            static const char *out_keys[6] = {"source_ip", "peer_ip", "forwarded_for", "real_ip", "user_agent", "peer_principal"};
            json_t *ctx = json_obj_get(fx, "ctx");
            strncat(pack, "platform=api_server,chat_id=api", sizeof(pack) - strlen(pack) - 1);
            if (ctx && ctx->type == JSON_OBJECT)
                for (int i = 0; i < 6; i++) {
                    json_t *v = json_obj_get(ctx, keys[i]);
                    if (!v || v->type != JSON_STRING || !*v->str_val) continue;
                    strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, out_keys[i], sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cron_origin_from_request");
    }
    return 0;
}
