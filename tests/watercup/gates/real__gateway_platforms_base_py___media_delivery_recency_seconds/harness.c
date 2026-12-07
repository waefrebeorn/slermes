/* gate: _media_delivery_recency_seconds */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_media_delivery_recency_seconds");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            int trust = (json_obj_get(fx, "trust") && json_obj_get(fx, "trust")->type == JSON_BOOL && json_obj_get(fx, "trust")->bool_val ? 1 : 0);
            const char *custom = (json_obj_get(fx, "custom") && json_obj_get(fx, "custom")->type == JSON_STRING ? json_obj_get(fx, "custom")->str_val : NULL);
            double v = 600.0;
            if (!trust) {
                v = 0.0;
            } else if (custom && *custom) {
                char *end = NULL;
                double parsed = strtod(custom, &end);
                if (end != custom) {
                    const char *q = end;
                    while (*q && isspace((unsigned char)*q)) q++;
                    if (*q == '\0') v = parsed > 0 ? parsed : 0.0;
                }
            }
            snprintf(pack, sizeof(pack), "%g", v);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_media_delivery_recency_seconds");
    }
    return 0;
}
