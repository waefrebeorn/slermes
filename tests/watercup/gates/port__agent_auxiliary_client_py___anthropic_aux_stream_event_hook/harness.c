/* gate: _anthropic_aux_stream_event_hook */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_anthropic_event_hook_core(int has_content, int cancel_requested, int past_deadline);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_anthropic_aux_stream_event_hook");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_anthropic_event_hook_core((json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_BOOL && json_obj_get(fx, "content")->bool_val ? 1 : 0), (json_obj_get(fx, "cancel") && json_obj_get(fx, "cancel")->type == JSON_BOOL && json_obj_get(fx, "cancel")->bool_val ? 1 : 0), (json_obj_get(fx, "past_deadline") && json_obj_get(fx, "past_deadline")->type == JSON_BOOL && json_obj_get(fx, "past_deadline")->bool_val ? 1 : 0));
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_anthropic_aux_stream_event_hook");
    }
    return 0;
}
