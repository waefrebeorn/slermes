/* gate: _close_cached_client */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_close_cached_client_core(int has_close, int close_raises, int close_awaitable, int close_async);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_close_cached_client");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int hc = json_obj_get(fx, "has_close") && json_obj_get(fx, "has_close")->type == JSON_BOOL && json_obj_get(fx, "has_close")->bool_val ? 1 : 0;
        int cr = json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0;
        int ca = json_obj_get(fx, "awaitable") && json_obj_get(fx, "awaitable")->type == JSON_BOOL && json_obj_get(fx, "awaitable")->bool_val ? 1 : 0;
        int cas = json_obj_get(fx, "close_async") && json_obj_get(fx, "close_async")->type == JSON_BOOL && json_obj_get(fx, "close_async")->bool_val ? 1 : 0;
        char *rr = auxc_close_cached_client_core(hc, cr, ca, cas);
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_close_cached_client");
    }
    return 0;
}
