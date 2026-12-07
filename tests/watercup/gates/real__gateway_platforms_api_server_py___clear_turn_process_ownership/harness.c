/* gate: _clear_turn_process_ownership */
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
        WCUP_BEGIN("_clear_turn_process_ownership");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            json_t *epochs = json_obj_get(fx, "epochs");
            const char *tid = NULL;
            json_t *tv = json_obj_get(fx, "task_id");
            if (tv && tv->type == JSON_STRING) tid = tv->str_val;
            long long epoch = 0;
            json_t *ev = json_obj_get(fx, "epoch");
            if (ev && ev->type == JSON_NUMBER) epoch = (long long)ev->num_val;
            int removed = 0;
            if (tid && *tid && epochs && epochs->type == JSON_OBJECT) {
                json_t *cur = json_obj_get(epochs, tid);
                if (cur && cur->type == JSON_NUMBER && (long long)cur->num_val == epoch) removed = 1;
            }
            char remaining[512] = "";
            if (epochs && epochs->type == JSON_OBJECT) {
                for (size_t i = 0; i < epochs->c.count; i++) {
                    if (removed && tid && strcmp(epochs->c.keys[i], tid) == 0) continue;
                    if (*remaining) strncat(remaining, ",", sizeof(remaining) - strlen(remaining) - 1);
                    strncat(remaining, epochs->c.keys[i], sizeof(remaining) - strlen(remaining) - 1);
                }
            }
            snprintf(pack, sizeof(pack), "%s|''|None", remaining);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_clear_turn_process_ownership");
    }
    return 0;
}
