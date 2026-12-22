/* gate: port__hermes_cli_plugins_cmd_py__cmd_install
 * Wired harness (was a 0-arg traced copy rendering "void").
 * Unknown-plugin arm only: both sides print the _fail
 * message to stdout and exit(1). winlibs has no fork(), so
 * the harness re-execs itself (--child, fixture via env)
 * under popen and renders "exit:<code>|<stdout>", mirroring
 * the twin's SystemExit capture. Temp home (no user plugins).
 * Fixture {"name": "..."}.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <sys/wait.h>
#include "watercup.h"
#include "slermes_json.h"


extern void cmd_install(const char *identifier, int force, int enable, const char *ref);

static char g_home[1000];
static void setup_home(void) {
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    snprintf(g_home, sizeof(g_home), "%swc_inst_home", td);
    if (g_home[strlen(g_home) - 1] == '/' || g_home[strlen(g_home) - 1] == 92) g_home[strlen(g_home) - 1] = 0;
    mkdir(g_home);
    setenv("SLERMES_HOME", g_home, 1);
    setenv("HERMES_HOME", g_home, 1);
}

static const char *fixture_name(const char *arg) {
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    if (!fx) return NULL;
    const json_t *nv = json_obj_get(fx, "name");
    /* leak fx deliberately: name points into it (process exits
     * or run_one ends right after); child case exits via port. */
    return (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : NULL;
}

static void run_one(const char *self, const char *arg) {
    WCUP_BEGIN("cmd_install");
    setup_home();
    setenv("WC_FIXTURE", arg, 1);
    char cmd[1300];
    snprintf(cmd, sizeof(cmd), "\"%s\" --child", self);
    FILE *p = popen(cmd, "r");
    char capbuf[16384];
    capbuf[0] = '\0';
    if (p) {
        _setmode(_fileno(p), _O_BINARY);
        size_t nr = fread(capbuf, 1, sizeof(capbuf) - 1, p);
        capbuf[nr] = '\0';
    }
    int status = p ? pclose(p) : -1;
    int code = (status != -1 && WIFEXITED(status)) ? WEXITSTATUS(status) : -1;
    /* strip CR (defensive; binary mode should prevent) */
    char *w = capbuf;
    for (char *r = capbuf; *r; r++) if (*r != 13) *w++ = *r;
    *w = '\0';
    char pack[20000];
    snprintf(pack, sizeof(pack), "exit:%d|%s", code, capbuf);
    WCUP_VALSTR(pack);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cmd_install");
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "--child") == 0) {
        setup_home();
        const char *arg = getenv("WC_FIXTURE");
        cmd_install(fixture_name(arg ? arg : "{}"), 0, 0, NULL);
        return 0;
    }
    if (argc < 3) { fprintf(stderr, "usage: %s cmd_install <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[0], argv[i]);
    return 0;
}
