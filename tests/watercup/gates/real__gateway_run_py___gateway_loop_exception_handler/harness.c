/* gate: _gateway_loop_exception_handler */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_loop_exc_core(int transient, int has_task, const char *task_name, char *out, size_t out_size);
static int wc_is_transient(const char *n) {
    static const char *names[] = {"TimedOut","NetworkError","ReadError","WriteError","ConnectError","ConnectTimeout","ReadTimeout","WriteTimeout","PoolTimeout","RemoteProtocolError","ServerDisconnectedError","ClientConnectorError","ClientOSError",NULL};
    if (!n) return 0;
    for (int i = 0; names[i]; i++) if (strcmp(n, names[i]) == 0) return 1;
    return 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_gateway_loop_exception_handler");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char le[512];
        const char *cn = json_obj_get(fx, "class_name") && json_obj_get(fx, "class_name")->type == JSON_STRING ? json_obj_get(fx, "class_name")->str_val : "";
        gw_loop_exc_core(wc_is_transient(cn),
            json_obj_get(fx, "task_name") && json_obj_get(fx, "task_name")->type == JSON_STRING ? 1 : 0,
            json_obj_get(fx, "task_name") && json_obj_get(fx, "task_name")->type == JSON_STRING ? json_obj_get(fx, "task_name")->str_val : NULL,
            le, sizeof(le));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", le);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_gateway_loop_exception_handler");
    }
    return 0;
}
