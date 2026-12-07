/* gate: _await_gateway_exit */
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
        WCUP_BEGIN("_await_gateway_exit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        pack[0] = '\0';
        {
            json_t *pids = json_obj_get(fx, "pids");
            json_t *seqs = json_obj_get(fx, "exists_seqs");
            double grace = (json_obj_get(fx, "grace_s") && json_obj_get(fx, "grace_s")->type == JSON_NUMBER) ? json_obj_get(fx, "grace_s")->num_val : 3.0;
            double poll = (json_obj_get(fx, "poll_s") && json_obj_get(fx, "poll_s")->type == JSON_NUMBER) ? json_obj_get(fx, "poll_s")->num_val : 1.0;
            long long iters = (long long)(grace / poll);
            if (iters < 1) iters = 1;
            long long orig[16];
            size_t norig = 0;
            if (pids && pids->type == JSON_ARRAY)
                for (size_t i = 0; i < pids->c.count && norig < 16; i++) {
                    json_t *pv = pids->c.items[i];
                    if (pv && pv->type == JSON_NUMBER) orig[norig++] = (long long)pv->num_val;
                }
            long long surv[16];
            size_t nsurv = norig;
            for (size_t i = 0; i < norig; i++) surv[i] = orig[i];
            long long ptrs[16] = {0};
            long long sleeps = 0;
            int broke = 0;
            for (long long it = 0; it < iters; it++) {
                size_t w = 0;
                for (size_t i = 0; i < nsurv; i++) {
                    long long pid = surv[i];
                    size_t pos = 0;
                    for (size_t k = 0; k < norig; k++) if (orig[k] == pid) pos = k;
                    int alive = 0;
                    if (seqs && seqs->type == JSON_OBJECT) {
                        char key[32];
                        snprintf(key, sizeof(key), "%lld", pid);
                        json_t *seqv = json_obj_get(seqs, key);
                        if (seqv && seqv->type == JSON_ARRAY && (size_t)ptrs[pos] < seqv->c.count) {
                            json_t *ev = seqv->c.items[ptrs[pos]++];
                            alive = ev && ev->type == JSON_BOOL && ev->bool_val;
                        }
                    }
                    if (alive) surv[w++] = pid;
                }
                nsurv = w;
                if (!nsurv) { broke = 1; break; }
                sleeps++;
            }
            if (!broke) {
                size_t w = 0;
                for (size_t i = 0; i < nsurv; i++) {
                    long long pid = surv[i];
                    size_t pos = 0;
                    for (size_t k = 0; k < norig; k++) if (orig[k] == pid) pos = k;
                    int alive = 0;
                    if (seqs && seqs->type == JSON_OBJECT) {
                        char key[32];
                        snprintf(key, sizeof(key), "%lld", pid);
                        json_t *seqv = json_obj_get(seqs, key);
                        if (seqv && seqv->type == JSON_ARRAY && (size_t)ptrs[pos] < seqv->c.count) {
                            json_t *ev = seqv->c.items[ptrs[pos]++];
                            alive = ev && ev->type == JSON_BOOL && ev->bool_val;
                        }
                    }
                    if (alive) surv[w++] = pid;
                }
                nsurv = w;
            }
            for (size_t i = 0; i < nsurv; i++) {
                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                char seg[32];
                snprintf(seg, sizeof(seg), "%lld", surv[i]);
                strncat(pack, seg, sizeof(pack) - strlen(pack) - 1);
            }
            char tail[64];
            snprintf(tail, sizeof(tail), "|sleeps:%lld", sleeps);
            strncat(pack, tail, sizeof(pack) - strlen(pack) - 1);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_await_gateway_exit");
    }
    return 0;
}
