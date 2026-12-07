/* gate: _handle_fork_session */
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
        WCUP_BEGIN("_handle_fork_session");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            json_t *body = json_obj_get(fx, "body");
            const char *fid = NULL;
            if (body && body->type == JSON_OBJECT) {
                json_t *v = json_obj_get(body, "id");
                if (!v || v->type == JSON_NULL) v = json_obj_get(body, "session_id");
                if (v && v->type == JSON_STRING) fid = v->str_val;
            }
            char fbuf[512] = "";
            if (fid) {
                const char *s = fid;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l >= sizeof(fbuf)) l = sizeof(fbuf) - 1;
                memcpy(fbuf, s, l); fbuf[l] = '\0';
            }
            if ((json_obj_get(fx, "get_err") && json_obj_get(fx, "get_err")->type == JSON_BOOL && json_obj_get(fx, "get_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "GETERR");
            } else if ((json_obj_get(fx, "read_err") && json_obj_get(fx, "read_err")->type == JSON_BOOL && json_obj_get(fx, "read_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "READERR");
            } else if (!*fbuf) {
                snprintf(pack, sizeof(pack), "generated");
            } else if ((json_obj_get(fx, "has_ctrl") && json_obj_get(fx, "has_ctrl")->type == JSON_BOOL && json_obj_get(fx, "has_ctrl")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "400:invalid_session_id");
            } else if ((json_obj_get(fx, "exists") && json_obj_get(fx, "exists")->type == JSON_BOOL && json_obj_get(fx, "exists")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "ERR409:session_exists");
            } else {
                snprintf(pack, sizeof(pack), "%s|create,end,read,replace,set_title", fbuf);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_fork_session");
    }
    return 0;
}
