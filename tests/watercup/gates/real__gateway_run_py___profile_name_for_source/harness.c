/* gate: _profile_name_for_source */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_profile_name_core(int multiplex, int routes_present, int matcher_raises, int matched, const char *matched_name, const char *matched_profile, int served_contains, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_profile_name_for_source");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pn[512];
        int served_contains = 0;
        {
            json_t *sv = fx ? json_obj_get(fx, "served") : NULL;
            json_t *pv = fx ? json_obj_get(fx, "mprofile") : NULL;
            const char *prof = (pv && pv->type == JSON_STRING) ? pv->str_val : NULL;
            if (sv && sv->type == JSON_ARRAY && prof) {
                for (size_t si2 = 0; si2 < sv->c.count; si2++) {
                    json_t *it = sv->c.items[si2];
                    if (it && it->type == JSON_STRING && it->str_val && strcmp(it->str_val, prof) == 0)
                        served_contains = 1;
                }
            }
        }
        gw_profile_name_core((json_obj_get(fx, "multiplex") && json_obj_get(fx, "multiplex")->type == JSON_BOOL && json_obj_get(fx, "multiplex")->bool_val ? 1 : 0), (json_obj_get(fx, "routes") && json_obj_get(fx, "routes")->type == JSON_BOOL && json_obj_get(fx, "routes")->bool_val ? 1 : 0), (json_obj_get(fx, "matcher_raises") && json_obj_get(fx, "matcher_raises")->type == JSON_BOOL && json_obj_get(fx, "matcher_raises")->bool_val ? 1 : 0), (json_obj_get(fx, "matched") && json_obj_get(fx, "matched")->type == JSON_BOOL && json_obj_get(fx, "matched")->bool_val ? 1 : 0), (json_obj_get(fx, "mname") && json_obj_get(fx, "mname")->type == JSON_STRING ? json_obj_get(fx, "mname")->str_val : NULL), (json_obj_get(fx, "mprofile") && json_obj_get(fx, "mprofile")->type == JSON_STRING ? json_obj_get(fx, "mprofile")->str_val : NULL), served_contains, pn, sizeof(pn));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", pn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_profile_name_for_source");
    }
    return 0;
}
