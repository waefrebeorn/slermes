/* gate: port__hermes_cli_cron_py__cron_list
 * Wired harness (was a 0-arg traced copy rendering "void").
 * Empty-store arm only: temp home with no cron/jobs.json,
 * capture stdout, render captured text. The non-empty
 * listing arm (banner/rows/warnings/next-run humanization)
 * is unmeasured -- port format diverges there.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"

extern void hermes_cli_cron_cron_list(int show_all);

static void run_one(const char *arg) {
    WCUP_BEGIN("hermes_cli_cron_cron_list");
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_cronlist_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    char cdir[1100];
    snprintf(cdir, sizeof(cdir), "%s/cron", home);
    mkdir(cdir);
    char jf[1200];
    snprintf(jf, sizeof(jf), "%s/jobs.json", cdir);
    unlink(jf);
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    int show_all = arg && strstr(arg, "true") ? 1 : 0;
    fflush(stdout);
    int sv = dup(1);
    FILE *cap = tmpfile();
    if (cap) dup2(fileno(cap), 1);
    hermes_cli_cron_cron_list(show_all);
    fflush(stdout);
    char capbuf[8192];
    capbuf[0] = '\0';
    if (cap) {
        dup2(sv, 1); close(sv);
        fflush(cap);
        rewind(cap);
        size_t nr = fread(capbuf, 1, sizeof(capbuf) - 1, cap);
        capbuf[nr] = '\0';
        fclose(cap);
    }
    WCUP_VALSTR(capbuf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("hermes_cli_cron_cron_list");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_cron_cron_list <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
