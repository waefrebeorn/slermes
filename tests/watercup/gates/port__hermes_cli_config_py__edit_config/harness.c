/* gate: edit_config
 *
 * Decision only: config_edit_plan decides, seeds, and PRINTS, returning the argv to run. Spawning an interactive
 * editor inside a gate is exactly what made the old harness hang (whole batch rc=124) -- the reference calls
 * subprocess.run([editor, path]), so the gate compares the DECISION.
 *
 * Each side owns a private home and rewrites its own prefix to "<HOME>" (derived with sizeof, never typed), so the
 * cup compares the shape of the path rather than two absolute directories.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern int config_edit_plan(char *out_editor, size_t ed_sz, char *out_path, size_t p_sz, int *out_created);

#define WC_HOME_TOKEN "<HOME>"

static void norm_sep(char *s) { for (; s && *s; s++) if (*s == '\\') *s = '/'; }

static void strip_home(const char *home, char *s) {
    char pre[4096];
    snprintf(pre, sizeof pre, "%s", home); norm_sep(pre);
    size_t pl = strlen(pre);
    if (pl && strncmp(s, pre, pl) == 0) {
        char tail[4096];
        snprintf(tail, sizeof tail, "%s", s + pl);
        snprintf(s, 4096, "%s%s", WC_HOME_TOKEN, tail);
    }
}

int main(int argc, char **argv) {
    const char *base = getenv("TEMP");
    if (!base) base = ".";
    char home[4096];
    snprintf(home, sizeof home, "%s/wc_edit_home", base);
    (void)argv;
    (void)argc;
    char ed[4096], path[4096];
    int created = 0;
    WCUP_BEGIN("edit_config");
    /* fresh-home semantics: a previous gate run seeded <home>/config.yaml
     * (created=0 thereafter); the twin uses mkdtemp per call, so remove
     * any leftover seed to make "created" deterministic. */
    { char cfgp[4096]; snprintf(cfgp, sizeof cfgp, "%s/config.yaml", home); remove(cfgp); }
    setenv("HERMES_HOME", home, 1);
    int st = config_edit_plan(ed, sizeof ed, path, sizeof path, &created);
    char pe[4096], pp[4096];
    snprintf(pe, sizeof pe, "%s", ed); norm_sep(pe); strip_home(home, pe);
    snprintf(pp, sizeof pp, "%s", path); norm_sep(pp); strip_home(home, pp);
    char line[9216];
    snprintf(line, sizeof line, "st=%d;created=%d;editor=%s;path=%s", st, created, pe, pp);
    WCUP_VALSTR(line);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("edit_config");
    return 0;
}
