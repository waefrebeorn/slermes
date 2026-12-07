/* gate: message_len_fn_for_chat */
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
        WCUP_BEGIN("message_len_fn_for_chat");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            const char *s = (json_obj_get(fx, "s") && json_obj_get(fx, "s")->type == JSON_STRING ? json_obj_get(fx, "s")->str_val : NULL) ? (json_obj_get(fx, "s") && json_obj_get(fx, "s")->type == JSON_STRING ? json_obj_get(fx, "s")->str_val : NULL) : "";
            long long n = 0;
            for (const unsigned char *p = (const unsigned char *)s; *p; p++)
                if ((*p & 0xC0) != 0x80) n++;
            snprintf(pack, sizeof(pack), "%lld", n);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("message_len_fn_for_chat");
    }
    return 0;
}
