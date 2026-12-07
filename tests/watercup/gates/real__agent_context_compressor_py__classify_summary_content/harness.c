/* gate: classify_summary_content */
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
        WCUP_BEGIN("classify_summary_content");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            const char *content = (json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL);
            const char *dd = strstr(content ? content : "", "[END OF PRIOR CONTEXT — COMPACTION SUMMARY BELOW]");
            if (dd) snprintf(pack, sizeof(pack), "merged");
            else if (content && (strncmp(content, "[CONTEXT COMPACTION", 20) == 0 || strncmp(content, "[CONTEXT SUMMARY]:", 18) == 0)) snprintf(pack, sizeof(pack), "standalone");
            else snprintf(pack, sizeof(pack), "None");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("classify_summary_content");
    }
    return 0;
}
