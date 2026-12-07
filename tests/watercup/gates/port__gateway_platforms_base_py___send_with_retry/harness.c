/* gate: _send_with_retry */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_send_retry_core(const json_t *outcomes, long long max_retries, double base_delay, double jitter, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_send_with_retry");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sr[4096];
        gw_send_retry_core(json_obj_get(fx, "outcomes"), (long long)((json_obj_get(fx, "max_retries") && json_obj_get(fx, "max_retries")->type == JSON_NUMBER ? json_obj_get(fx, "max_retries")->num_val : 0.0)), (json_obj_get(fx, "base_delay") && json_obj_get(fx, "base_delay")->type == JSON_NUMBER ? json_obj_get(fx, "base_delay")->num_val : 0.0), (json_obj_get(fx, "jitter") && json_obj_get(fx, "jitter")->type == JSON_NUMBER ? json_obj_get(fx, "jitter")->num_val : 0.0), sr, sizeof(sr));
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", sr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_send_with_retry");
    }
    return 0;
}
