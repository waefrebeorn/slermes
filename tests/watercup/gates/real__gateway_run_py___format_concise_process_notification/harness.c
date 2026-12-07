/* gate: _format_concise_process_notification */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_concise_notify_core(const char *command, int exit_is_none, long long exit_code, const char *exit_str, const char *output, int has_duration, double duration, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_concise_process_notification");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cn[16384];
        json_t *ec = fx ? json_obj_get(fx, "exit_code") : NULL;
        json_t *du = fx ? json_obj_get(fx, "duration") : NULL;
        gw_concise_notify_core(
            json_obj_get(fx, "command") && json_obj_get(fx, "command")->type == JSON_STRING ? json_obj_get(fx, "command")->str_val : "",
            (!ec || ec->type == JSON_NULL) ? 1 : 0,
            ec && ec->type == JSON_NUMBER ? (long long)ec->num_val : 0,
            ec && ec->type == JSON_STRING ? ec->str_val : NULL,
            json_obj_get(fx, "output") && json_obj_get(fx, "output")->type == JSON_STRING ? json_obj_get(fx, "output")->str_val : "",
            du && du->type == JSON_NUMBER ? 1 : 0,
            du && du->type == JSON_NUMBER ? du->num_val : 0.0,
            cn, sizeof(cn));
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", cn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_concise_process_notification");
    }
    return 0;
}
