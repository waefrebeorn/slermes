/* gate: _probe_loop_tick_socket_sustained */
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
        WCUP_BEGIN("_probe_loop_tick_socket_sustained");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *seq = json_obj_get(fx, "sequence");
            long long strikes = (long long)(json_obj_get(fx, "strikes") && json_obj_get(fx, "strikes")->type == JSON_NUMBER ? json_obj_get(fx, "strikes")->num_val : 0.0);
            long long probes = 0, sleeps = 0;
            const char *result = "0";
            for (long long attempt = 0; attempt < strikes; attempt++) {
                json_t *v = (seq && seq->type == JSON_ARRAY && (size_t)attempt < seq->c.count) ? seq->c.items[attempt] : NULL;
                probes++;
                if (v && v->type == JSON_BOOL && v->bool_val) { result = "1"; break; }
                if (!v || v->type == JSON_NULL) { result = "none"; break; }
                if (attempt < strikes - 1) sleeps++;
            }
            snprintf(pack, sizeof(pack), "%s|%lld|%lld", result, probes, sleeps);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_probe_loop_tick_socket_sustained");
    }
    return 0;
}
