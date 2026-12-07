/* gate: _handle_create_job */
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
        WCUP_BEGIN("_handle_create_job");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *body = json_obj_get(fx, "body");
            const char *name = "";
            const char *schedule = "";
            long long repeat_kind = 0;
            if (body && body->type == JSON_OBJECT) {
                json_t *nv = json_obj_get(body, "name");
                if (nv && nv->type == JSON_STRING) name = nv->str_val;
                json_t *sv = json_obj_get(body, "schedule");
                if (sv && sv->type == JSON_STRING) schedule = sv->str_val;
                json_t *rv = json_obj_get(body, "repeat");
                if (rv && rv->type != JSON_NULL) repeat_kind = (rv->type == JSON_NUMBER && rv->num_val >= 1) ? 1 : 2;
            }
            char name_buf[512], sched_buf[512];
            {
                const char *s = name;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l >= sizeof(name_buf)) l = sizeof(name_buf) - 1;
                memcpy(name_buf, s, l); name_buf[l] = '\0';
                const char *s2 = schedule;
                while (*s2 && isspace((unsigned char)*s2)) s2++;
                size_t l2 = strlen(s2);
                while (l2 > 0 && isspace((unsigned char)s2[l2 - 1])) l2--;
                if (l2 >= sizeof(sched_buf)) l2 = sizeof(sched_buf) - 1;
                memcpy(sched_buf, s2, l2); sched_buf[l2] = '\0';
            }
            long long maxlen = (long long)(json_obj_get(fx, "max_name") && json_obj_get(fx, "max_name")->type == JSON_NUMBER ? json_obj_get(fx, "max_name")->num_val : 0.0);
            if ((json_obj_get(fx, "guard_err") && json_obj_get(fx, "guard_err")->type == JSON_BOOL && json_obj_get(fx, "guard_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "GUARDERR");
            } else if (!*name_buf) {
                snprintf(pack, sizeof(pack), "400:Name is required");
            } else if ((long long)strlen(name_buf) > maxlen) {
                snprintf(pack, sizeof(pack), "400:Name must be \xe2\x89\xa4 %lld characters", maxlen);
            } else if (!*sched_buf) {
                snprintf(pack, sizeof(pack), "400:Schedule is required");
            } else if ((json_obj_get(fx, "prompt_err") && json_obj_get(fx, "prompt_err")->type == JSON_BOOL && json_obj_get(fx, "prompt_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "PERR");
            } else if (repeat_kind == 2) {
                snprintf(pack, sizeof(pack), "400:Repeat must be a positive integer");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|%s", (json_obj_get(fx, "created_id") && json_obj_get(fx, "created_id")->type == JSON_STRING ? json_obj_get(fx, "created_id")->str_val : NULL) ? (json_obj_get(fx, "created_id") && json_obj_get(fx, "created_id")->type == JSON_STRING ? json_obj_get(fx, "created_id")->str_val : NULL) : "", name_buf, sched_buf);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_create_job");
    }
    return 0;
}
