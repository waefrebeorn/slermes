/* gate: _looks_like_compaction_summary */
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
        WCUP_BEGIN("_looks_like_compaction_summary");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *msg = json_obj_get(fx, "msg");
            const char *content = (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL);
            const char *role = (msg && msg->type == JSON_OBJECT && json_obj_get(msg, "role") && json_obj_get(msg, "role")->type == JSON_STRING) ? json_obj_get(msg, "role")->str_val : NULL;
            int has_meta = 0;
            if (msg && msg->type == JSON_OBJECT) {
                json_t *mv = json_obj_get(msg, "_compressed_summary");
                has_meta = mv && mv->type != JSON_NULL && !(mv->type == JSON_BOOL && !mv->bool_val) && !(mv->type == JSON_STRING && !*mv->str_val);
            }
            const char *end_marker = "--- END OF CONTEXT SUMMARY \xe2\x80\x94 respond to the message below, not the summary above ---";
            const char *merged_hdr = "[PRIOR CONTEXT \xe2\x80\x94 for reference only; not a new message]";
            int ok = 0;
            if (content) {
                size_t cl = strlen(content);
                while (cl > 0 && isspace((unsigned char)content[cl - 1])) cl--;
                size_t el = strlen(end_marker);
                int ends = cl >= el && strncmp(content + cl - el, end_marker, el) == 0;
                int merged = strncmp(content, merged_hdr, strlen(merged_hdr)) == 0;
                int role_block = role && !strcmp(role, "tool");
                int ua_block = role && (!strcmp(role, "user") || !strcmp(role, "assistant")) && !has_meta;
                if (ends && !merged && !role_block && !ua_block) {
                    char head[512];
                    size_t hl = cl < 280 ? cl : 280;
                    if (hl >= sizeof(head)) hl = sizeof(head) - 1;
                    memcpy(head, content, hl);
                    head[hl] = '\0';
                    ok = has_meta || strstr(head, "CONTEXT COMPACTION") != NULL || strstr(head, "Conversation Summary") != NULL;
                }
            }
            snprintf(pack, sizeof(pack), "%d", ok ? 1 : 0);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_looks_like_compaction_summary");
    }
    return 0;
}
