/* gate: _get_media_client */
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
        WCUP_BEGIN("_get_media_client");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *cached = (json_obj_get(fx, "cached_label") && json_obj_get(fx, "cached_label")->type == JSON_STRING ? json_obj_get(fx, "cached_label")->str_val : NULL);
            if (cached && *cached) snprintf(pack, sizeof(pack), "%s", cached);
            else if ((json_obj_get(fx, "client_enabled") && json_obj_get(fx, "client_enabled")->type == JSON_BOOL && json_obj_get(fx, "client_enabled")->bool_val ? 1 : 0) && (json_obj_get(fx, "url") && json_obj_get(fx, "url")->type == JSON_STRING ? json_obj_get(fx, "url")->str_val : NULL)) snprintf(pack, sizeof(pack), "built:%s:%s", (json_obj_get(fx, "media_base") && json_obj_get(fx, "media_base")->type == JSON_STRING ? json_obj_get(fx, "media_base")->str_val : NULL) ? (json_obj_get(fx, "media_base") && json_obj_get(fx, "media_base")->type == JSON_STRING ? json_obj_get(fx, "media_base")->str_val : NULL) : "", (json_obj_get(fx, "gateway_id") && json_obj_get(fx, "gateway_id")->type == JSON_STRING ? json_obj_get(fx, "gateway_id")->str_val : NULL) ? (json_obj_get(fx, "gateway_id") && json_obj_get(fx, "gateway_id")->type == JSON_STRING ? json_obj_get(fx, "gateway_id")->str_val : NULL) : "");
            else snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_media_client");
    }
    return 0;
}
