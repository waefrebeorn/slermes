/* gate: _media_delivery_denied_paths */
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
        WCUP_BEGIN("_media_delivery_denied_paths");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        pack[0] = '\0';
        {
            json_t *homes = json_obj_get(fx, "homes");
            json_t *prefixes = json_obj_get(fx, "prefixes");
            json_t *subs = json_obj_get(fx, "home_subs");
            json_t *cred_roots = json_obj_get(fx, "cred_roots");
            json_t *cred_rels = json_obj_get(fx, "cred_rels");
            json_t *kanban_dbs = json_obj_get(fx, "kanban_dbs");
            /* emit in LIVE composition order */
            if (prefixes && prefixes->type == JSON_ARRAY)
                for (size_t i = 0; i < prefixes->c.count; i++) {
                    json_t *it = prefixes->c.items[i];
                    if (!it || it->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, it->str_val, sizeof(pack) - strlen(pack) - 1);
                }
            if (homes && homes->type == JSON_ARRAY && subs && subs->type == JSON_ARRAY)
                for (size_t hi = 0; hi < homes->c.count; hi++) {
                    json_t *hv = homes->c.items[hi];
                    if (!hv || hv->type != JSON_STRING) continue;
                    for (size_t si = 0; si < subs->c.count; si++) {
                        json_t *sv = subs->c.items[si];
                        if (!sv || sv->type != JSON_STRING) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, hv->str_val, sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, "/", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, sv->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
                }
            if (cred_roots && cred_roots->type == JSON_ARRAY && cred_rels && cred_rels->type == JSON_ARRAY)
                for (size_t ri = 0; ri < cred_roots->c.count; ri++) {
                    json_t *rv = cred_roots->c.items[ri];
                    if (!rv || rv->type != JSON_STRING) continue;
                    for (size_t ci = 0; ci < cred_rels->c.count; ci++) {
                        json_t *cv = cred_rels->c.items[ci];
                        if (!cv || cv->type != JSON_STRING) continue;
                        if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, rv->str_val, sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, "/", sizeof(pack) - strlen(pack) - 1);
                        strncat(pack, cv->str_val, sizeof(pack) - strlen(pack) - 1);
                    }
                }
            if (kanban_dbs && kanban_dbs->type == JSON_ARRAY)
                for (size_t i = 0; i < kanban_dbs->c.count; i++) {
                    json_t *it = kanban_dbs->c.items[i];
                    if (!it || it->type != JSON_STRING) continue;
                    if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                    strncat(pack, it->str_val, sizeof(pack) - strlen(pack) - 1);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_media_delivery_denied_paths");
    }
    return 0;
}
