/* gate: _running_agent_count */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_running_items_core(const json_t *entries, int filter_sentinel, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_running_agent_count");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ri[4096];
        gw_running_items_core(json_obj_get(fx, "entries"), 0, ri, sizeof(ri));
        int cnt = 0;
        /* count entries with has_agent via raw entries array */
        json_t *ents = json_obj_get(fx, "entries");
        if (ents && ents->type == JSON_ARRAY) {
            for (size_t i = 0; i < ents->c.count; i++) {
                json_t *e = ents->c.items[i];
                if (e && e->type == JSON_OBJECT && json_obj_get(e, "tag") && json_obj_get(e, "tag")->type == JSON_STRING) cnt++;
            }
        }
        char pack[64];
        snprintf(pack, sizeof(pack), "%d", cnt);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_running_agent_count");
    }
    return 0;
}
