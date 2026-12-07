/* gate: supports_native_task_cards */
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
        WCUP_BEGIN("supports_native_task_cards");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *ops = json_obj_get(fx, "supported_ops");
            int found = 0;
            if (ops && ops->type == JSON_ARRAY)
                for (size_t i = 0; i < ops->c.count; i++) {
                    json_t *ov = ops->c.items[i];
                    if (ov && ov->type == JSON_STRING && strcmp(ov->str_val, "task_card") == 0) found = 1;
                }
            snprintf(pack, sizeof(pack), "%d", found);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("supports_native_task_cards");
    }
    return 0;
}
