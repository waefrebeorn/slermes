/* gate: _notify_aux_progress direct port -- hook call count */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
typedef void (*aux_progress_hook_t)(void *arg);
extern aux_progress_hook_t aux__aux_progress_hook(aux_progress_hook_t hook, void *arg, void **prev_arg_out);
extern void aux__notify_aux_progress(void);
static int g_calls;
static void counting_hook(void *arg) { (void)arg; g_calls++; }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        g_calls = 0;
        WCUP_BEGIN("_notify_aux_progress");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int install = (fx && json_obj_get(fx, "install") && json_obj_get(fx, "install")->type == JSON_BOOL && json_obj_get(fx, "install")->bool_val) ? 1 : 0;
        int ncall = (fx && json_obj_get(fx, "calls") && json_obj_get(fx, "calls")->type == JSON_NUMBER) ? (int)json_obj_get(fx, "calls")->num_val : 0;
        void *prev_arg = NULL;
        aux_progress_hook_t prev = aux__aux_progress_hook(install ? counting_hook : NULL, NULL, &prev_arg);
        (void)prev;
        for (int k = 0; k < ncall; k++) aux__notify_aux_progress();
        char pack[64];
        snprintf(pack, sizeof(pack), "%d", g_calls);
        WCUP_VALSTR(pack);
        aux__aux_progress_hook(prev, prev_arg, NULL);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_notify_aux_progress");
    }
    return 0;
}
