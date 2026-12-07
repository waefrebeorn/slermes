/* gate: _dedupe_append */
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
        WCUP_BEGIN("_dedupe_append");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *items = json_obj_get(fx, "items");
            const char *value0 = (json_obj_get(fx, "value") && json_obj_get(fx, "value")->type == JSON_STRING ? json_obj_get(fx, "value")->str_val : NULL);
            char value[1024] = "";
            if (value0) {
                const char *s = value0;
                while (*s && isspace((unsigned char)*s)) s++;
                size_t l = strlen(s);
                while (l > 0 && isspace((unsigned char)s[l - 1])) l--;
                if (l >= sizeof(value)) l = sizeof(value) - 1;
                memcpy(value, s, l); value[l] = '\0';
            }
            long long limit = (long long)(json_obj_get(fx, "limit") && json_obj_get(fx, "limit")->type == JSON_NUMBER ? json_obj_get(fx, "limit")->num_val : 0.0);
            int found = 0;
            long long count = 0;
            if (items && items->type == JSON_ARRAY) {
                count = (long long)items->c.count;
                for (size_t i = 0; i < items->c.count; i++) {
                    json_t *it = items->c.items[i];
                    if (it && it->type == JSON_STRING && strcmp(it->str_val, value) == 0) found = 1;
                }
            }
            int append_it = *value && !found && count < limit;
            int first = 1;
            if (items && items->type == JSON_ARRAY)
                for (size_t i = 0; i < items->c.count; i++) {
                    json_t *it = items->c.items[i];
                    if (!first) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    first = 0;
                    if (it && it->type == JSON_STRING) strncat(pack, it->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            if (append_it) {
                if (!first) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, value, sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_dedupe_append");
    }
    return 0;
}
