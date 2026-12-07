/* gate: _evict_oldest */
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
        WCUP_BEGIN("_evict_oldest");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *keys = json_obj_get(fx, "keys");
            long long cap = (json_obj_get(fx, "cap") && json_obj_get(fx, "cap")->type == JSON_NUMBER) ? (long long)json_obj_get(fx, "cap")->num_val : 512;
            long long n = (keys && keys->type == JSON_ARRAY) ? (long long)keys->c.count : 0;
            long long skip = n > cap ? n - cap : 0;
            if (keys && keys->type == JSON_ARRAY)
                for (long long i = skip; i < n; i++) {
                    json_t *kv = keys->c.items[i];
                    if (!kv || kv->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, kv->str_val, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_evict_oldest");
    }
    return 0;
}
