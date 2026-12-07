/* gate: _run_protected_sync_provider_call -- direct vs protected paths */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_run_protected_sync_provider_call(int (*fn)(void *ctx), void *ctx);
extern bool auxc_aux_interrupt_protected(void);
extern void aux_interrupt_protected_inc(void);
extern void aux_interrupt_protected_dec(void);
static int g_seen;
static int probe_fn(void *ctx) {
    (void)ctx;
    g_seen = auxc_aux_interrupt_protected() ? 1 : 0;
    return 7;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        g_seen = 0;
        WCUP_BEGIN("_run_protected_sync_provider_call");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int prot = (fx && json_obj_get(fx, "protected") && json_obj_get(fx, "protected")->type == JSON_BOOL && json_obj_get(fx, "protected")->bool_val) ? 1 : 0;
        if (prot) aux_interrupt_protected_inc();
        int rc = auxc_run_protected_sync_provider_call(probe_fn, NULL);
        int after = auxc_aux_interrupt_protected() ? 1 : 0;
        if (prot) aux_interrupt_protected_dec();
        char pack[64];
        snprintf(pack, sizeof(pack), "%d:%d:%d", rc, g_seen, after);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_run_protected_sync_provider_call");
    }
    return 0;
}
