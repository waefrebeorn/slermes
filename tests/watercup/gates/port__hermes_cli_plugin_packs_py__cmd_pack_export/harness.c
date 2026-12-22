/* gate: port__hermes_cli_plugin_packs_py__cmd_pack_export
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


extern void cmd_pack_export(int enabled_only, const char *name);

static char g_home[1000];
static void setup_home(void) {
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    static int counter = 0;
    counter++;
    snprintf(g_home, sizeof(g_home), "%swc_pack_home_%lu_%d", td,
             (unsigned long)GetCurrentProcessId(), counter);
    if (g_home[strlen(g_home) - 1] == '/' || g_home[strlen(g_home) - 1] == 92) g_home[strlen(g_home) - 1] = 0;
    mkdir(g_home);
    setenv("SLERMES_HOME", g_home, 1);
    setenv("HERMES_HOME", g_home, 1);
}

static void pack_child(const char *arg) {
    /* Merge stderr into stdout: Python twin renders
     * stderr(warnings)+stdout(YAML) concatenated; the C port
     * prints warnings to stderr before the YAML either way. */
    dup2(1, 2);
    char kind[32] = "";
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    if (fx) {
        const char *k = json_string_value(json_obj_get(fx, "kind"));
        if (k) snprintf(kind, sizeof(kind), "%s", k);
        json_free(fx);
    }
    char pdir[1200];
    snprintf(pdir, sizeof(pdir), "%s/plugins", g_home);
    if (strcmp(kind, "local") == 0 || strcmp(kind, "provenance") == 0) {
        mkdir(pdir);
        char sub[1400];
        snprintf(sub, sizeof(sub), "%s/localplug", pdir);
        mkdir(sub);
        if (strcmp(kind, "provenance") == 0) {
            snprintf(sub, sizeof(sub), "%s/gitplug", pdir);
            mkdir(sub);
            char meta[1400];
            snprintf(meta, sizeof(meta), "%s/.install-metadata.json", pdir);
            FILE *fh = fopen(meta, "w");
            if (fh) {
                fputs("{\"gitplug\":{\"source\":\"https://github.com/owner/repo.git\","
                      "\"revision\":\"ABCDEF0123456789ABCDEF0123456789ABCDEF01\"}}", fh);
                fclose(fh);
            }
        }
    }
    cmd_pack_export(0, "my-hermes-pack");
}

static void run_one(const char *self, const char *arg) {
    WCUP_BEGIN("cmd_pack_export");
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
    WCUP_END("cmd_pack_export");
}

int main(int argc, char **argv) {
    if (argc >= 2 && strcmp(argv[1], "--child") == 0) {
        setup_home();
        const char *arg = getenv("WC_FIXTURE");
        pack_child(arg ? arg : "{}");
        return 0;
    }
    if (argc < 3) { fprintf(stderr, "usage: %s cmd_pack_export <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[0], argv[i]);
    return 0;
}
