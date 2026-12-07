/* gate: _purge */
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
        WCUP_BEGIN("_purge");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *entries = json_obj_get(fx, "entries");
            long long now = (long long)(json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0);
            long long ttl = (long long)(json_obj_get(fx, "ttl") && json_obj_get(fx, "ttl")->type == JSON_NUMBER ? json_obj_get(fx, "ttl")->num_val : 0.0);
            long long max_items = (long long)(json_obj_get(fx, "max_items") && json_obj_get(fx, "max_items")->type == JSON_NUMBER ? json_obj_get(fx, "max_items")->num_val : 0.0);
            /* simulate LIVE purge on (key, ts) pairs in order */
            char keys[64][128];
            long long tss[64];
            int n = 0;
            if (entries && entries->type == JSON_ARRAY)
                for (size_t i = 0; i < entries->c.count && n < 64; i++) {
                    json_t *e = entries->c.items[i];
                    if (!e || e->type != JSON_ARRAY || e->c.count < 2) continue;
                    json_t *kv = e->c.items[0];
                    json_t *tv = e->c.items[1];
                    if (!kv || kv->type != JSON_STRING || !tv || tv->type != JSON_NUMBER) continue;
                    snprintf(keys[n], sizeof(keys[n]), "%s", kv->str_val);
                    tss[n] = (long long)tv->num_val;
                    n++;
                }
            int alive[64];
            int na = 0;
            for (int i = 0; i < n; i++)
                if (!(now - tss[i] > ttl)) alive[na++] = i;
            while (na > max_items && na > 0) {
                for (int i = 1; i < na; i++) alive[i - 1] = alive[i];
                na--;
            }
            for (int i = 0; i < na; i++) {
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                strncat(pack, keys[alive[i]], sizeof(pack) - strlen(pack) - 1);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_purge");
    }
    return 0;
}
