/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool whatsapp_common_is_broadcast_chat(const char *chat_id);
static void run_one(const char *arg) {
    WCUP_BEGIN("whatsapp_common_is_broadcast_chat");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
    const char *val = (vv && vv->type == JSON_STRING) ? vv->str_val : NULL;
    bool r = whatsapp_common_is_broadcast_chat(val);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("whatsapp_common_is_broadcast_chat");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
