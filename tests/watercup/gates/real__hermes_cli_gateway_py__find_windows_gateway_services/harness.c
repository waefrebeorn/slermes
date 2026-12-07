/* gate: find_windows_gateway_services */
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
        WCUP_BEGIN("find_windows_gateway_services");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *svcs = json_obj_get(fx, "services");
            json_t *procs = json_obj_get(fx, "profile_processes");
            if (svcs && svcs->type == JSON_ARRAY && procs && procs->type == JSON_ARRAY)
                for (size_t i = 0; i < svcs->c.count; i++) {
                    json_t *sv = svcs->c.items[i];
                    if (!sv || sv->type != JSON_OBJECT) continue;
                    json_t *ownedv = json_obj_get(sv, "owned");
                    json_t *statusv = json_obj_get(sv, "status");
                    json_t *spidv = json_obj_get(sv, "pid");
                    json_t *namev = json_obj_get(sv, "name");
                    if (!(ownedv && ownedv->type == JSON_BOOL && ownedv->bool_val)) continue;
                    if (!statusv || statusv->type != JSON_STRING || strcmp(statusv->str_val, "running") != 0) continue;
                    long long spid = (spidv && spidv->type == JSON_NUMBER) ? (long long)spidv->num_val : 0;
                    if (spid <= 0) continue;
                    for (size_t k = 0; k < procs->c.count; k++) {
                        json_t *pp = procs->c.items[k];
                        if (!pp || pp->type != JSON_OBJECT) continue;
                        json_t *anc = json_obj_get(pp, "ancestors");
                        int has_spid = 0;
                        if (anc && anc->type == JSON_ARRAY)
                            for (size_t a = 0; a < anc->c.count; a++) {
                                json_t *av = anc->c.items[a];
                                if (av && av->type == JSON_NUMBER && (long long)av->num_val == spid) has_spid = 1;
                            }
                        if (!has_spid) continue;
                        json_t *desc = json_obj_get(pp, "descendants");
                        int has_gw = 0;
                        long long gw = (json_obj_get(pp, "pid") && json_obj_get(pp, "pid")->type == JSON_NUMBER) ? (long long)json_obj_get(pp, "pid")->num_val : 0;
                        if (desc && desc->type == JSON_ARRAY)
                            for (size_t d = 0; d < desc->c.count; d++) {
                                json_t *dv = desc->c.items[d];
                                if (dv && dv->type == JSON_NUMBER && (long long)dv->num_val == gw) has_gw = 1;
                            }
                        if (!has_gw) continue;
                        json_t *profv = json_obj_get(pp, "profile");
                        if (*pack) strncat(pack, ";", sizeof(pack) - strlen(pack) - 1);
                        char seg[512];
                        snprintf(seg, sizeof(seg), "%s:%s:%lld:%lld", (namev && namev->type == JSON_STRING) ? namev->str_val : "", (profv && profv->type == JSON_STRING) ? profv->str_val : "", spid, gw);
                        strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
                    }
                }
            if (!*pack) snprintf(pack, sizeof(pack), "0");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("find_windows_gateway_services");
    }
    return 0;
}
