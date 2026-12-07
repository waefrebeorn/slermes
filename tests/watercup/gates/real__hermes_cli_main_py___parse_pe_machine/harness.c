/* gate: _parse_pe_machine */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
#include <stdint.h>
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_pe_machine");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            if ((json_obj_get(fx, "truncated") && json_obj_get(fx, "truncated")->type == JSON_BOOL && json_obj_get(fx, "truncated")->bool_val ? 1 : 0)) snprintf(pack, sizeof(pack), "raise:ValueError");
            else snprintf(pack, sizeof(pack), "%lld", (long long)(json_obj_get(fx, "machine") && json_obj_get(fx, "machine")->type == JSON_NUMBER ? json_obj_get(fx, "machine")->num_val : 0.0));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_pe_machine");
    }
    return 0;
}
