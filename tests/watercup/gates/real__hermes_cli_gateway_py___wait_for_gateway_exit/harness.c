/* gate: _wait_for_gateway_exit */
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
        WCUP_BEGIN("_wait_for_gateway_exit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *seq = json_obj_get(fx, "pid_seq");
            double timeout = (json_obj_get(fx, "timeout") && json_obj_get(fx, "timeout")->type == JSON_NUMBER ? json_obj_get(fx, "timeout")->num_val : 0.0);
            json_t *fav = json_obj_get(fx, "force_after");
            int has_force = fav && fav->type == JSON_NUMBER;
            double force_after = has_force ? fav->num_val : 0;
            double step = (json_obj_get(fx, "clock_step") && json_obj_get(fx, "clock_step")->type == JSON_NUMBER ? json_obj_get(fx, "clock_step")->num_val : 0.0);
            double clock = 0.0;
            double deadline = clock + timeout; clock += step;
            double force_deadline = has_force ? clock + force_after : 0;
            if (has_force) clock += step;
            int force_sent = 0;
            long long term_calls = 0;
            long long sleeps = 0;
            size_t sidx = 0;
            long long result = -1;
            char printed[512] = "";
            while (1) {
                double now = clock; clock += step;
                if (!(now < deadline)) break;
                long long pid = -1;
                if (seq && seq->type == JSON_ARRAY && seq->c.count) {
                    size_t use = sidx < seq->c.count ? sidx : seq->c.count - 1;
                    if (sidx < seq->c.count) sidx++;
                    json_t *pv = seq->c.items[use];
                    if (pv && pv->type == JSON_NUMBER) pid = (long long)pv->num_val;
                }
                if (pid < 0) { result = 1; break; }
                if (has_force && !force_sent) {
                    double now2 = clock; clock += step;
                    if (now2 >= force_deadline) {
                        term_calls++;
                        force_sent = 1;
                        snprintf(printed, sizeof(printed), "\xe2\x9a\xa0 Gateway PID %lld did not exit gracefully; sent SIGKILL", pid);
                    }
                }
                sleeps++;
            }
            if (result < 0) {
                long long pid = -1;
                if (seq && seq->type == JSON_ARRAY && seq->c.count) {
                    size_t use = sidx < seq->c.count ? sidx : seq->c.count - 1;
                    json_t *pv = seq->c.items[use];
                    if (pv && pv->type == JSON_NUMBER) pid = (long long)pv->num_val;
                }
                if (pid >= 0) {
                    result = 0;
                    snprintf(printed, sizeof(printed), "\xe2\x9a\xa0 Gateway PID %lld still running after %gs \xe2\x80\x94 restart may fail", pid, timeout);
                } else result = 1;
            }
            snprintf(pack, sizeof(pack), "%lld|term:%lld|sleeps:%lld|%s", result, term_calls, sleeps, printed);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_wait_for_gateway_exit");
    }
    return 0;
}
