/* gate: send_image */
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
        WCUP_BEGIN("send_image");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        {
            const char *cap = (json_obj_get(fx, "caption") && json_obj_get(fx, "caption")->type == JSON_STRING ? json_obj_get(fx, "caption")->str_val : NULL);
            const char *url = (json_obj_get(fx, "image_url") && json_obj_get(fx, "image_url")->type == JSON_STRING ? json_obj_get(fx, "image_url")->str_val : NULL);
            char content[1024];
            if (cap && *cap) snprintf(content, sizeof(content), "%s\n%s", cap, url ? url : "");
            else snprintf(content, sizeof(content), "%s", url ? url : "");
            snprintf(pack, sizeof(pack), "%s|%s|%s|False", (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) ? (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) : "", content, (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL) ? (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL) : "");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_image");
    }
    return 0;
}
