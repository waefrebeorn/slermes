/* gate: _request_audit_log_suffix */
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
        WCUP_BEGIN("_request_audit_log_suffix");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *ctx = json_obj_get(fx, "ctx_pairs");
            int any = 0;
            if (ctx && ctx->type == JSON_ARRAY)
                for (size_t i = 0; i < ctx->c.count; i++) {
                    json_t *pair = ctx->c.items[i];
                    if (!pair || pair->type != JSON_ARRAY || pair->c.count < 2) continue;
                    json_t *k = pair->c.items[0];
                    json_t *v = pair->c.items[1];
                    if (!k || k->type != JSON_STRING) continue;
                    if (!v || v->type == JSON_NULL) continue;
                    if (v->type == JSON_STRING && !*v->str_val) continue;
                    if (any) strncat(pack, " ", sizeof(pack) - strlen(pack) - 1);
                    any = 1;
                    strncat(pack, k->str_val, sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "='", sizeof(pack) - strlen(pack) - 1);
                    if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        snprintf(nb, sizeof(nb), "%%lld", (long long)v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    }
                    strncat(pack, "'", sizeof(pack) - strlen(pack) - 1);
                }
            if (!any) snprintf(pack, sizeof(pack), "source='unknown'");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_request_audit_log_suffix");
    }
    return 0;
}
