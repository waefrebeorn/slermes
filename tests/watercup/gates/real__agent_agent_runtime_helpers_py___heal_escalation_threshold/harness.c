/* gate: _heal_escalation_threshold
 * Wired harness: calls heal_escalation_threshold
 * (agent_runtime_helpers_gaps.c) through the real config loader.
 * The previous harness echoed the fixture expected field.
 * Per case, the twin's stubbed config dict is materialized as
 * <SLERMES_HOME>/config.yaml (JSON is valid YAML) in a temp home;
 * absent/empty config mirrors the twin default (threshold 7).
 * Temp home cleaned up on exit.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
extern int heal_escalation_threshold(void);

static int home_ready = 0;
static char home_dir[1024];

static void ensure_home(void) {
    if (home_ready) return;
    home_ready = 1;
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    snprintf(home_dir, sizeof(home_dir), "%s/slermes_hetXXXXXX", td);
    if (!mkdtemp(home_dir)) snprintf(home_dir, sizeof(home_dir), "%s", td);
    setenv("SLERMES_HOME", home_dir, 1);
    unsetenv("HERMES_HOME");
}

static void write_config(json_t *fx) {
    json_t *cfgv = fx ? json_obj_get(fx, "config") : NULL;
    char *ser = NULL;
    if (cfgv && cfgv->type == JSON_OBJECT && cfgv->c.count > 0)
        ser = json_serialize(cfgv);
    if (!ser) ser = strdup("{\"agent\":{\"sanitizer_heal_escalation_threshold\":7}}");
    char path[1200];
    snprintf(path, sizeof(path), "%s/config.yaml", home_dir);
    FILE *f = fopen(path, "wb");
    if (f) { fputs(ser, f); fclose(f); }
    free(ser);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_heal_escalation_threshold");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        ensure_home();
        write_config(fx);
        char numbuf[32];
        snprintf(numbuf, sizeof(numbuf), "%d", heal_escalation_threshold());
        WCUP_VALSTR(numbuf);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_heal_escalation_threshold");
    }
    if (home_ready) {
        char path[1200];
        snprintf(path, sizeof(path), "%s/config.yaml", home_dir);
        remove(path);
        rmdir(home_dir);
    }
    return 0;
}
