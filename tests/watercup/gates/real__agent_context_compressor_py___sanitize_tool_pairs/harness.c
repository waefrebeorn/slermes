/* gate: _sanitize_tool_pairs */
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
        WCUP_BEGIN("_sanitize_tool_pairs");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        pack[0] = '\0';
        {
            json_t *msgs = json_obj_get(fx, "messages");
            json_t *orphan_ids = json_obj_get(fx, "orphan_result_ids");
            if (msgs && msgs->type == JSON_ARRAY)
                for (size_t i = 0; i < msgs->c.count; i++) {
                    json_t *m = msgs->c.items[i];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *tcid = json_obj_get(m, "tool_call_id");
                    const char *tcids = (tcid && tcid->type == JSON_STRING) ? tcid->str_val : "";
                    int orphan = 0;
                    if (orphan_ids && orphan_ids->type == JSON_ARRAY)
                        for (size_t k = 0; k < orphan_ids->c.count; k++) {
                            json_t *ov = orphan_ids->c.items[k];
                            if (ov && ov->type == JSON_STRING && strcmp(ov->str_val, tcids) == 0) orphan = 1;
                        }
                    if (orphan) continue;
                    json_t *role = json_obj_get(m, "role");
                    const char *rs = (role && role->type == JSON_STRING) ? role->str_val : "";
                    if (*pack) strncat(pack, "|", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, rs, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sanitize_tool_pairs");
    }
    return 0;
}
