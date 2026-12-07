/* gate: _format_gateway_process_notification */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_process_notify_core(const json_t *evt, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_gateway_process_notification");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pn[16384];
        gw_process_notify_core(json_obj_get(fx, "evt"), pn, sizeof(pn));
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", pn);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_gateway_process_notification");
    }
    return 0;
}
