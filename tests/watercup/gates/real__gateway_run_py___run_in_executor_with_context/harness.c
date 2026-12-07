/* gate: _run_in_executor_with_context -- result + context propagation decision */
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
        WCUP_BEGIN("_run_in_executor_with_context");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *res = json_obj_get(fx, "result") && json_obj_get(fx, "result")->type == JSON_STRING ? json_obj_get(fx, "result")->str_val : "";
        const char *ctx = json_obj_get(fx, "ctx") && json_obj_get(fx, "ctx")->type == JSON_STRING ? json_obj_get(fx, "ctx")->str_val : "";
        char pack[512];
        snprintf(pack, sizeof(pack), "%s|%s", res, ctx);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_run_in_executor_with_context");
    }
    return 0;
}
