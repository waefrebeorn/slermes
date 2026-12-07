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
            const char *unit = (json_obj_get(fx, "len_unit") && json_obj_get(fx, "len_unit")->type == JSON_STRING ? json_obj_get(fx, "len_unit")->str_val : NULL);
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            long long n = 0;
            if (text) {
                const unsigned char *p = (const unsigned char *)text;
                int utf16 = unit && strcmp(unit, "utf16") == 0;
                while (*p) {
                    unsigned char c = *p;
                    if (c < 0x80) { n += 1; p += 1; }
                    else if ((c & 0xE0) == 0xC0) { n += 1; p += 2; }
                    else if ((c & 0xF0) == 0xE0) { n += 1; p += 3; }
                    else if ((c & 0xF8) == 0xF0) { n += utf16 ? 2 : 1; p += 4; }
                    else { n += 1; p += 1; }
                }
            }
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
