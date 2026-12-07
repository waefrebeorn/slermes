/* gate: _fresh_compaction_message_copy */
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
        WCUP_BEGIN("_fresh_compaction_message_copy");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *msg = json_obj_get(fx, "message");
            static const char *marker = "_db_persisted";
            if (msg && msg->type == JSON_OBJECT) {
                for (size_t i = 0; i < msg->c.count; i++) {
                    const char *k = msg->c.keys[i];
                    if (strcmp(k, marker) == 0) continue;
                    json_t *v = msg->c.items[i];
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, k, sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, "=", sizeof(pack) - strlen(pack) - 1);
                    if (v->type == JSON_STRING) strncat(pack, v->str_val, sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NUMBER) {
                        char nb[64];
                        snprintf(nb, sizeof(nb), "%%lld", (long long)v->num_val);
                        strncat(pack, nb, sizeof(pack) - strlen(pack) - 1);
                    } else if (v->type == JSON_BOOL) strncat(pack, v->bool_val ? "True" : "False", sizeof(pack) - strlen(pack) - 1);
                    else if (v->type == JSON_NULL) strncat(pack, "None", sizeof(pack) - strlen(pack) - 1);
                    else strncat(pack, "other", sizeof(pack) - strlen(pack) - 1);
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_fresh_compaction_message_copy");
    }
    return 0;
}
