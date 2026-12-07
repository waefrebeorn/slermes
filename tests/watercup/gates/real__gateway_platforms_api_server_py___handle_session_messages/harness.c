/* gate: _handle_session_messages */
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
        WCUP_BEGIN("_handle_session_messages");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            json_t *q = json_obj_get(fx, "query");
            const char *order = NULL;
            const char *raw_limit = NULL;
            const char *raw_offset = "0";
            if (q && q->type == JSON_OBJECT) {
                json_t *v;
                v = json_obj_get(q, "order"); if (v && v->type == JSON_STRING) order = v->str_val;
                v = json_obj_get(q, "limit"); if (v && v->type == JSON_STRING) raw_limit = v->str_val;
                v = json_obj_get(q, "offset"); if (v && v->type == JSON_STRING) raw_offset = v->str_val;
            }
            int order_bad = order && strcmp(order, "oldest") != 0 && strcmp(order, "latest") != 0;
            long long offset = -1;
            long long req_limit = -1;
            int parse_ok = 1;
            {
                char *endp = NULL;
                if (raw_offset) { offset = strtoll(raw_offset, &endp, 10); if (!endp || *endp != '\0') parse_ok = 0; }
                if (raw_limit) { req_limit = strtoll(raw_limit, &endp, 10); if (!endp || *endp != '\0') parse_ok = 0; }
                if (!parse_ok) { offset = -1; req_limit = -1; }
            }
            if ((json_obj_get(fx, "get_err") && json_obj_get(fx, "get_err")->type == JSON_BOOL && json_obj_get(fx, "get_err")->bool_val ? 1 : 0)) {
                snprintf(pack, sizeof(pack), "GETERR");
            } else if (order_bad) {
                snprintf(pack, sizeof(pack), "ERR400:invalid_pagination");
            } else if (offset < 0 || (raw_limit && req_limit < 0)) {
                snprintf(pack, sizeof(pack), "ERR400:invalid_pagination");
            } else {
                int default_page = raw_limit == NULL;
                int latest_page = (order && strcmp(order, "latest") == 0) || (!order && default_page);
                long long limit = default_page ? 500 : (req_limit < 500 ? req_limit : 500);
                (void)latest_page;
                snprintf(pack, sizeof(pack), "%s|%lld|%lld|%s", (json_obj_get(fx, "resolved_id") && json_obj_get(fx, "resolved_id")->type == JSON_STRING ? json_obj_get(fx, "resolved_id")->str_val : NULL) ? (json_obj_get(fx, "resolved_id") && json_obj_get(fx, "resolved_id")->type == JSON_STRING ? json_obj_get(fx, "resolved_id")->str_val : NULL) : "", limit, offset, order ? order : (default_page ? "latest" : "oldest"));
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_session_messages");
    }
    return 0;
}
