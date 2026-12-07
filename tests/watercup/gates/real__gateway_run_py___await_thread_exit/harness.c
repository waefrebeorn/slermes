/* gate: _await_thread_exit */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_await_thread_core(int thread_none, int alive_after);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_await_thread_exit");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_await_thread_core((json_obj_get(fx, "none") && json_obj_get(fx, "none")->type == JSON_BOOL && json_obj_get(fx, "none")->bool_val ? 1 : 0), (json_obj_get(fx, "alive") && json_obj_get(fx, "alive")->type == JSON_BOOL && json_obj_get(fx, "alive")->bool_val ? 1 : 0));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_await_thread_exit");
    }
    return 0;
}
