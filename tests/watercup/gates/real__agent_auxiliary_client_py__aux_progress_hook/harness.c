/* gate: aux_progress_hook direct port -- install/restore sequence */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
typedef void (*aux_progress_hook_t)(void *arg);
extern aux_progress_hook_t aux__aux_progress_hook(aux_progress_hook_t hook, void *arg, void **prev_arg_out);
extern int aux__aux_progress_active(void);
extern void aux__aux_progress_hook_restore(aux_progress_hook_t prev, void *prev_arg);
extern void aux__notify_aux_progress(void);
static int g_calls;
static void counting_hook(void *arg) { (void)arg; g_calls++; }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        g_calls = 0;
        WCUP_BEGIN("aux_progress_hook");
        char *err = NULL;
        (void)json_parse(argv[i], &err);
        int before = aux__aux_progress_active();
        void *prev_arg = NULL;
        aux_progress_hook_t prev = aux__aux_progress_hook(counting_hook, NULL, &prev_arg);
        int inside = aux__aux_progress_active();
        aux__notify_aux_progress();
        aux__aux_progress_hook_restore(prev, prev_arg);
        int after = aux__aux_progress_active();
        char pack[128];
        snprintf(pack, sizeof(pack), "%d:%d:%d:%d", before ? 1 : 0, inside ? 1 : 0, g_calls, after ? 1 : 0);
        WCUP_VALSTR(pack);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("aux_progress_hook");
    }
    return 0;
}
