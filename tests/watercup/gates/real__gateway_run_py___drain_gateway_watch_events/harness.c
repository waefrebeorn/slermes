/* gate: _drain_gateway_watch_events */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *gw_drain_watch_core(const json_t *events);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_drain_gateway_watch_events");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = gw_drain_watch_core(json_obj_get(fx, "events"));
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_drain_gateway_watch_events");
    }
    return 0;
}
