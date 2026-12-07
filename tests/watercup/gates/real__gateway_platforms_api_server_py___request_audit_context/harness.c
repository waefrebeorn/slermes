/* gate: _request_audit_context */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_log_core(const char *value, int is_null, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_request_audit_context");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *hdrs = json_obj_get(fx, "headers");
            const char *remote = (json_obj_get(fx, "remote") && json_obj_get(fx, "remote")->type == JSON_STRING ? json_obj_get(fx, "remote")->str_val : NULL);
            const char *peer = (json_obj_get(fx, "peer_ip") && json_obj_get(fx, "peer_ip")->type == JSON_STRING ? json_obj_get(fx, "peer_ip")->str_val : NULL);
            const char *method = (json_obj_get(fx, "method") && json_obj_get(fx, "method")->type == JSON_STRING ? json_obj_get(fx, "method")->str_val : NULL);
            const char *path_qs = (json_obj_get(fx, "path_qs") && json_obj_get(fx, "path_qs")->type == JSON_STRING ? json_obj_get(fx, "path_qs")->str_val : NULL);
            char fields[8][1024];
            const char *hvals[8];
            long long maxlens[8] = {200, 200, 200, 200, 16, 500, 300, 128};
            const char *hkeys[8] = {"X-Forwarded-For", "X-Real-IP", NULL, NULL, NULL, NULL, "User-Agent", "X-Hermes-Peer-Principal"};
            for (int i = 0; i < 8; i++) hvals[i] = NULL;
            if (hdrs && hdrs->type == JSON_OBJECT) {
                json_t *v;
                v = json_obj_get(hdrs, "X-Forwarded-For"); if (v && v->type == JSON_STRING) hvals[2] = v->str_val;
                v = json_obj_get(hdrs, "X-Real-IP"); if (v && v->type == JSON_STRING) hvals[3] = v->str_val;
                v = json_obj_get(hdrs, "User-Agent"); if (v && v->type == JSON_STRING) hvals[6] = v->str_val;
                v = json_obj_get(hdrs, "X-Hermes-Peer-Principal"); if (v && v->type == JSON_STRING) hvals[7] = v->str_val;
            }
            hvals[0] = remote && *remote ? remote : peer;
            hvals[1] = peer;
            hvals[4] = method;
            hvals[5] = path_qs;
            static const char *names[8] = {"remote", "peer_ip", "forwarded_for", "real_ip", "method", "path", "user_agent", "peer_principal"};
            pack[0] = '\0';
            for (int i = 0; i < 8; i++) {
                gw_apis_clean_log_core(hvals[i], hvals[i] == NULL, maxlens[i], fields[i], sizeof(fields[i]));
                if (i) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, names[i], sizeof(pack) - strlen(pack) - 1);
                strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, fields[i], sizeof(pack) - strlen(pack) - 1);
            }
            (void)hkeys;
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_request_audit_context");
    }
    return 0;
}
