/* gate: port__hermes_cli_plugins_cmd_py__cmd_list
 * Wired harness (was a 0-arg traced copy rendering "void").
 * Empty-after-filter arm only: temp home (no user plugins),
 * no_bundled=1, capture stdout for default/json/plain modes.
 * Fixture {"json": bool, "plain": bool}.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"
#include "slermes_json.h"

extern void cmd_list(int opt_json, int opt_plain, int opt_no_bundled_or_user,
                     int opt_enabled_only);

static void run_one(const char *arg) {
    WCUP_BEGIN("cmd_list");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    int opt_json = 0, opt_plain = 0;
    const json_t *jv = fx ? json_obj_get(fx, "json") : NULL;
    if (jv && jv->type == JSON_BOOL && jv->bool_val) opt_json = 1;
    const json_t *pv = fx ? json_obj_get(fx, "plain") : NULL;
    if (pv && pv->type == JSON_BOOL && pv->bool_val) opt_plain = 1;
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_cmdlist_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    fflush(stdout);
    int sv = dup(1);
    FILE *cap = tmpfile();
    if (cap) dup2(fileno(cap), 1);
    cmd_list(opt_json, opt_plain, 1, 0);
    fflush(stdout);
    char capbuf[16384];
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
    WCUP_END("cmd_list");
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cmd_list <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
