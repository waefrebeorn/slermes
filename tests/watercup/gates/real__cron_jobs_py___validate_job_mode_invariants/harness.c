/* gate: _validate_job_mode_invariants -- {"ms":..,"mu":..,"na":0/1,"script":..} pack kind */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern char *cronjobs_validate_job_mode_invariants(const char *monitor_script,
                                                   const char *monitor_url,
                                                   bool no_agent,
                                                   const char *script);
static const char *jstrv(json_t *o, const char *k) {
    json_t *v = o ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("SLERMES_HOME", ".", 1);
    setenv("HERMES_HOME", ".", 1);
    _mkdir("scripts");
    { FILE *f = fopen("scripts/my script.sh", "w"); if (f) { fputs("echo ok", f); fclose(f); } }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_validate_job_mode_invariants");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *nav = fx ? json_obj_get(fx, "na") : NULL;
        char *r = cronjobs_validate_job_mode_invariants(
            jstrv(fx, "ms"), jstrv(fx, "mu"),
            nav && nav->type == JSON_BOOL && nav->bool_val,
            jstrv(fx, "script"));
        const char *kind = "ok";
        if (r) {
            if (strstr(r, "mutually exclusive")) kind = "both";
            else if (strstr(r, "cannot be combined")) kind = "combined";
            else if (strstr(r, "requires a script")) kind = "noscript";
            else if (strstr(r, "command line")) kind = "command-line";
            else kind = "other";
        }
        WCUP_VALSTR(kind);
        free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validate_job_mode_invariants");
    }
    return 0;
}
