/* gate: _mark_streaming_tts_completed_turn */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_turn_key_core(const char *session_key, int marker_present, const char *marker, const char *event_message_id, const char *event_update_id, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_mark_streaming_tts_completed_turn");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tk[1024];
        gw_turn_key_core((json_obj_get(fx, "session_key") && json_obj_get(fx, "session_key")->type == JSON_STRING ? json_obj_get(fx, "session_key")->str_val : NULL), (json_obj_get(fx, "marker_present") && json_obj_get(fx, "marker_present")->type == JSON_BOOL && json_obj_get(fx, "marker_present")->bool_val ? 1 : 0), (json_obj_get(fx, "marker") && json_obj_get(fx, "marker")->type == JSON_STRING ? json_obj_get(fx, "marker")->str_val : NULL), (json_obj_get(fx, "event_message_id") && json_obj_get(fx, "event_message_id")->type == JSON_STRING ? json_obj_get(fx, "event_message_id")->str_val : NULL), (json_obj_get(fx, "event_update_id") && json_obj_get(fx, "event_update_id")->type == JSON_STRING ? json_obj_get(fx, "event_update_id")->str_val : NULL), tk, sizeof(tk));
        char pack[2048];
        {
            json_t *done = json_obj_get(fx, "completed");
            int have = 0;
            if (done && done->type == JSON_ARRAY)
                for (size_t i = 0; i < done->c.count; i++) {
                    json_t *it = done->c.items[i];
                    if (it && it->type == JSON_STRING && strcmp(it->str_val, tk) == 0) have = 1;
                }
            snprintf(pack, sizeof(pack), "%s", (strcmp(tk, "none") != 0 && !have) ? "added" : "same");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_mark_streaming_tts_completed_turn");
    }
    return 0;
}
