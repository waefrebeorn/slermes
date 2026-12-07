/* gate: _systemd_restart_wait_timeout */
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
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_systemd_restart_wait_timeout");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[256];
        {
            json_t *props = json_obj_get(fx, "props");
            double budget = 0.0;
            static const char *names[2] = {"RestartUSec", "TimeoutStartUSec"};
            for (int i = 0; i < 2; i++) {
                json_t *v = props ? json_obj_get(props, names[i]) : NULL;
                const char *raw = (v && v->type == JSON_STRING) ? v->str_val : "";
                int all_digit = *raw != '\0';
                for (const char *p = raw; *p; p++) if (!isdigit((unsigned char)*p)) all_digit = 0;
                double us = -1;
                if (all_digit) us = atof(raw);
                else if (!strcmp(raw, "5s")) us = 5000000.0;
                else if (!strcmp(raw, "2min")) us = 120000000.0;
                if (us >= 0) budget += us / 1000000.0;
            }
            snprintf(pack, sizeof(pack), "%g", 60.0 + budget);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_systemd_restart_wait_timeout");
    }
    return 0;
}
