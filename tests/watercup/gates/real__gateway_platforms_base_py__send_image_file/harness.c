/* gate: send_image_file */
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
        WCUP_BEGIN("send_image_file");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        snprintf(pack, sizeof(pack), "send_image_file|image|%s|%s|%s|%s", (json_obj_get(fx, "image_path") && json_obj_get(fx, "image_path")->type == JSON_STRING ? json_obj_get(fx, "image_path")->str_val : NULL) ? (json_obj_get(fx, "image_path") && json_obj_get(fx, "image_path")->type == JSON_STRING ? json_obj_get(fx, "image_path")->str_val : NULL) : "", (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) ? (json_obj_get(fx, "chat_id") && json_obj_get(fx, "chat_id")->type == JSON_STRING ? json_obj_get(fx, "chat_id")->str_val : NULL) : "", (json_obj_get(fx, "caption") && json_obj_get(fx, "caption")->type == JSON_STRING ? json_obj_get(fx, "caption")->str_val : NULL) ? (json_obj_get(fx, "caption") && json_obj_get(fx, "caption")->type == JSON_STRING ? json_obj_get(fx, "caption")->str_val : NULL) : "", (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL) ? (json_obj_get(fx, "reply_to") && json_obj_get(fx, "reply_to")->type == JSON_STRING ? json_obj_get(fx, "reply_to")->str_val : NULL) : "");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("send_image_file");
    }
    return 0;
}
