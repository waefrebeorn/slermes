/* gate: format_tool_event */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_tool_event_core(int is_chunk, int mode_kind, int has_args, int has_preview, const char *emoji, const char *tool, const char *preview, const char *formatted_preview, const char *args_str, const char *keys_repr, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_tool_event");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char te[8192];
        gw_tool_event_core((json_obj_get(fx, "is_chunk") && json_obj_get(fx, "is_chunk")->type == JSON_BOOL && json_obj_get(fx, "is_chunk")->bool_val ? 1 : 0), (json_obj_get(fx, "verbose") && json_obj_get(fx, "verbose")->type == JSON_BOOL && json_obj_get(fx, "verbose")->bool_val ? 1 : 0), (json_obj_get(fx, "has_args") && json_obj_get(fx, "has_args")->type == JSON_BOOL && json_obj_get(fx, "has_args")->bool_val ? 1 : 0), (json_obj_get(fx, "has_preview") && json_obj_get(fx, "has_preview")->type == JSON_BOOL && json_obj_get(fx, "has_preview")->bool_val ? 1 : 0), (json_obj_get(fx, "emoji") && json_obj_get(fx, "emoji")->type == JSON_STRING ? json_obj_get(fx, "emoji")->str_val : NULL), (json_obj_get(fx, "tool") && json_obj_get(fx, "tool")->type == JSON_STRING ? json_obj_get(fx, "tool")->str_val : NULL), (json_obj_get(fx, "preview") && json_obj_get(fx, "preview")->type == JSON_STRING ? json_obj_get(fx, "preview")->str_val : NULL), (json_obj_get(fx, "formatted") && json_obj_get(fx, "formatted")->type == JSON_STRING ? json_obj_get(fx, "formatted")->str_val : NULL), (json_obj_get(fx, "args_str") && json_obj_get(fx, "args_str")->type == JSON_STRING ? json_obj_get(fx, "args_str")->str_val : NULL), (json_obj_get(fx, "keys_repr") && json_obj_get(fx, "keys_repr")->type == JSON_STRING ? json_obj_get(fx, "keys_repr")->str_val : NULL), te, sizeof(te));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", te);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("format_tool_event");
    }
    return 0;
}
