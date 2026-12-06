/* gate: _schedule_cadence_seconds -- pack seconds or "none" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern bool cronjobs_schedule_cadence_seconds(const json_t *schedule, double *out_seconds);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_schedule_cadence_seconds");
        char *err = NULL;
        json_t *sched = json_parse(argv[i], &err);
        double out = 0;
        bool ok = cronjobs_schedule_cadence_seconds(sched, &out);
        char pack[64];
        if (ok) { char fb[64]; snprintf(fb, sizeof(fb), "%.17g", out);
          if (!strchr(fb, '.') && !strchr(fb, 'e') && !strchr(fb, 'E') && !strstr(fb, "inf") && !strstr(fb, "nan"))
              snprintf(pack, sizeof(pack), "%s.0", fb);
          else snprintf(pack, sizeof(pack), "%s", fb); }
        else snprintf(pack, sizeof(pack), "none");
        WCUP_VALSTR(pack);
        if (sched) json_free(sched);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_schedule_cadence_seconds");
    }
    return 0;
}
