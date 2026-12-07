/* gate: max_message_length_for_chat */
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
        WCUP_BEGIN("max_message_length_for_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            long long v = (long long)(json_obj_get(fx, "max_len") && json_obj_get(fx, "max_len")->type == JSON_NUMBER ? json_obj_get(fx, "max_len")->num_val : 0.0);
            snprintf(pack, sizeof(pack), "%lld", v ? v : 4096);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("max_message_length_for_chat");
    }
    return 0;
}
