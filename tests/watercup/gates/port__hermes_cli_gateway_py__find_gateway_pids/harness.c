/* gate: find_gateway_pids */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);static void gw_append_unique(char *joined, size_t n, long long pid, long long exclude_pid, const long long *excl, size_t nexcl, long long self_pid) {
    if (pid <= 0 || pid == self_pid || pid == exclude_pid) return;
    for (size_t i = 0; i < nexcl; i++) if (excl[i] == pid) return;
    {
        const char *p = joined;
        while (*p) {
            if (atoll(p) == pid) return;
            const char *cm = strchr(p, ',');
            if (!cm) break;
            p = cm + 1;
        }
    }
    if (*joined) strncat(joined, ",", n - strlen(joined) - 1);
    char seg[32];
    snprintf(seg, sizeof(seg), "%lld", pid);
    strncat(joined, seg, n - strlen(joined) - 1);
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("find_gateway_pids");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            long long self_pid = 9999;
            json_t *excl = json_obj_get(fx, "exclude");
            long long exclbuf[16];
            size_t nexcl = 0;
            if (excl && excl->type == JSON_ARRAY)
                for (size_t i = 0; i < excl->c.count && nexcl < 16; i++) {
                    json_t *iv = excl->c.items[i];
                    if (iv && iv->type == JSON_NUMBER) exclbuf[nexcl++] = (long long)iv->num_val;
                }
            if (!(json_obj_get(fx, "all_profiles") && json_obj_get(fx, "all_profiles")->type == JSON_BOOL && json_obj_get(fx, "all_profiles")->bool_val ? 1 : 0)) {
                json_t *ov = json_obj_get(fx, "owned");
                long long owned = (ov && ov->type == JSON_NUMBER) ? (long long)ov->num_val : 0;
                gw_append_unique(pack, sizeof(pack), owned, -1, exclbuf, nexcl, self_pid);
            }
            json_t *svc = json_obj_get(fx, "service_pids");
            if (svc && svc->type == JSON_ARRAY)
                for (size_t i = 0; i < svc->c.count; i++) {
                    json_t *iv = svc->c.items[i];
                    if (iv && iv->type == JSON_NUMBER) gw_append_unique(pack, sizeof(pack), (long long)iv->num_val, -1, exclbuf, nexcl, self_pid);
                }
            json_t *scan = json_obj_get(fx, "scan_pids");
            if (scan && scan->type == JSON_ARRAY)
                for (size_t i = 0; i < scan->c.count; i++) {
                    json_t *iv = scan->c.items[i];
                    if (iv && iv->type == JSON_NUMBER) gw_append_unique(pack, sizeof(pack), (long long)iv->num_val, -1, exclbuf, nexcl, self_pid);
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("find_gateway_pids");
    }
    return 0;
}
