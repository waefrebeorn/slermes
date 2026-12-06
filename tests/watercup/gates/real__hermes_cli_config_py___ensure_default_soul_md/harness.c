/* gate: real__hermes_cli_config_py___ensure_default_soul_md
 *
 * Sandbox SOUL.md fixtures: missing, legacy-bare, legacy-oldgen,
 * custom, dangling-link, working-link, dir. Pack "<linkflag>|<content>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"

extern void config_py_ensure_default_soul_md(const char *home);

static const char *BARE_SCAFFOLD =
    "# Hermes Agent Persona\n\n<!--\n"
    "This file defines the agent's personality and tone.\n"
    "The agent will embody whatever you write here.\n"
    "Edit this to customize how Hermes communicates with you.\n\n"
    "This file is loaded fresh each message -- no restart needed.\n"
    "Delete the contents (or this file) to use the default personality.\n-->";

static const char *OLD_GEN =
    "You are Hermes Agent, an intelligent AI assistant created by Nous Research. You are helpful, "
    "knowledgeable, and direct. You assist users with a wide range of tasks including answering questions, "
    "writing and editing code, analyzing information, creative work, and executing actions via your tools. "
    "You communicate clearly, admit uncertainty when appropriate, and prioritize being genuinely useful over "
    "being verbose unless otherwise directed below. Be targeted and efficient in your exploration and "
    "investigations.";

static void wf(const char *path, const char *content) {
    FILE *f = fopen(path, "wb");
    if (f) { fwrite(content, 1, strlen(content), f); fclose(f); }
}

static void setup(const char *mode) {
    remove("SOUL.md");
    remove("target.md");
    _rmdir("SOUL.md");
    if (strcmp(mode, "missing") == 0) return;
    if (strcmp(mode, "legacy-bare") == 0) { wf("SOUL.md", BARE_SCAFFOLD); return; }
    if (strcmp(mode, "legacy-oldgen") == 0) { wf("SOUL.md", OLD_GEN); return; }
    if (strcmp(mode, "custom") == 0) { wf("SOUL.md", "My custom persona.\n"); return; }
    if (strcmp(mode, "dangling") == 0) { symlink("no_such_target.md", "SOUL.md"); return; }
    if (strcmp(mode, "worklink") == 0) { wf("target.md", BARE_SCAFFOLD); symlink("target.md", "SOUL.md"); return; }
    if (strcmp(mode, "dir") == 0) { mkdir("SOUL.md", 0755); return; }
}

static void pack_state(char *pack, size_t pack_sz) {
    struct stat lst;
    if (lstat("SOUL.md", &lst) != 0) { snprintf(pack, pack_sz, "-|<missing>"); return; }
    int islink = (S_ISLNK(lst.st_mode)) ? 1 : 0;
    if ((lst.st_mode & S_IFMT) == S_IFDIR) { snprintf(pack, pack_sz, "%d|<dir>", islink); return; }
    FILE *f = fopen("SOUL.md", "rb");
    if (!f) { snprintf(pack, pack_sz, "%d|<unreadable>", islink); return; }
    char buf[16384];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    snprintf(pack, pack_sz, "%d|%s", islink, buf);
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_default_soul_md");
        setup(argv[i]);
        config_py_ensure_default_soul_md(".");
        char pack[16600];
        pack_state(pack, sizeof(pack));
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_default_soul_md");
    }
    return 0;
}
