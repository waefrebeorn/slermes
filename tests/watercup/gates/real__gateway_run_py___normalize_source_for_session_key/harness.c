/* gate: _normalize_source_for_session_key */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_normalize_source_core(int resolver_raises, const char *recovered, const char *orig_thread, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_source_for_session_key");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ns[512];
        gw_normalize_source_core((json_obj_get(fx, "raises") && json_obj_get(fx, "raises")->type == JSON_BOOL && json_obj_get(fx, "raises")->bool_val ? 1 : 0), (json_obj_get(fx, "recovered") && json_obj_get(fx, "recovered")->type == JSON_STRING ? json_obj_get(fx, "recovered")->str_val : NULL), (json_obj_get(fx, "orig_thread") && json_obj_get(fx, "orig_thread")->type == JSON_STRING ? json_obj_get(fx, "orig_thread")->str_val : NULL), ns, sizeof(ns));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", ns);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_source_for_session_key");
    }
    return 0;
}
