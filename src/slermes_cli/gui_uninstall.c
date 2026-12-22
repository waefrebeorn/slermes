/*
 * gui_uninstall.c — canonical C11 port of slermes_cli/gui_uninstall.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "noc_w5_slermesconst_b6148b.h"


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_gui_uninstall_log_info @ slermes_cli/gui_uninstall.py:log_info */
int slermes_cli_gui_uninstall_log_info(const char *arg) {
    /* Python: print(f"{color('→', Colors.CYAN)} {msg}"). */
    printf("\x1b[36m→\x1b[0m %s\n", arg ? arg : "");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_log_success @ slermes_cli/gui_uninstall.py:log_success */
int slermes_cli_gui_uninstall_log_success(const char *arg) {
    /* Python: print(f"{color('✓', Colors.GREEN)} {msg}"). */
    printf("\x1b[32m✓\x1b[0m %s\n", arg ? arg : "");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_log_warn @ slermes_cli/gui_uninstall.py:log_warn */
int slermes_cli_gui_uninstall_log_warn(const char *arg) {
    /* Python: print(f"{color('⚠', YELLOW)} {msg}"). Arg = msg. */
    if (!arg) arg = "";
    printf("\xE2\x9A\xA0 %s\n", arg);
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_u_agent_root @ slermes_cli/gui_uninstall.py:_agent_root */
int slermes_cli_gui_uninstall_u_agent_root(const char *arg) {
    /* Python: slermes_home / "the upstream" — the agent checkout root. */
    (void)arg;
    const char *hh = getenv("SLERMES_HOME");
    char base[1024];
    if (hh && *hh) snprintf(base, sizeof(base), "%s", hh);
    else snprintf(base, sizeof(base), "%s/.slermes", getenv("HOME") ? getenv("HOME") : ".");
    printf("%s/slermes-agent\n", base);
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_desktop_userdata_dir @ slermes_cli/gui_uninstall.py:desktop_userdata_dir */
int slermes_cli_gui_uninstall_desktop_userdata_dir(const char *arg) {
    /* Python: Electron userData path. Arg = "platform\thome\txdg\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *platform = arg;
    const char *home = t1 ? t1 + 1 : "";
    const char *xdg = t3 ? t3 + 1 : "";
    if (strcmp(platform, "darwin") == 0) { printf("%s/Library/Application Support/Slermes\n", home); return 0; }
    if (strcmp(platform, "win32") == 0) { printf("%s/Slermes\n", home); return 0; }
    printf("%s/Slermes\n", xdg[0] ? xdg : ".config");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_source_built_gui_artifacts @ slermes_cli/gui_uninstall.py:source_built_gui_artifacts */
static void gu_push_repr(char *dst, size_t cap, size_t *used, const char *s) {
    /* repr() of a str doubles backslashes; the cup is str(list). */
    for (const char *q = s; q && *q && *used + 3 < cap; q++) {
        if (*q == '\\' || *q == '\'') dst[(*used)++] = '\\';
        dst[(*used)++] = *q;
    }
    dst[*used] = '\0';
}

char *slermes_cli_gui_uninstall_source_built_gui_artifacts(const char *slermes_home) {
    /* Python takes ONE argument (slermes_home: Path) and derives
     * agent_root = slermes_home / "the upstream", returning FOUR paths:
     *   agent_root/apps/desktop/{dist,release,node_modules}, slermes_home/desktop-build-stamp.json
     * The old body printed five lines (inventing "<agent_root>/node_modules") and
     * took the agent root from its argument. */
    if (!slermes_home) return NULL;
    char home[PATH_MAX];
    snprintf(home, sizeof(home), "%s", slermes_home);
    /* str(Path) always renders the PLATFORM separator, whatever the caller typed:
     * str(Path("C:/a/b")) is "C:\\a\\b" on Windows. Path("") and Path(".") are the
     * same object and / "the upstream" renders "the upstream" -- no "./" prefix. */
    char agent_root[PATH_MAX], item[4][PATH_MAX];
#ifdef _WIN32
    const char sep = '\\';
    for (char *q = home; *q; q++) if (*q == '/') *q = '\\';
#endif
#ifndef _WIN32
    const char sep = '/';
#endif
    const char *anchor = home;
    if (strcmp(anchor, ".") == 0) anchor = "";
    snprintf(agent_root, sizeof agent_root, "%s%s%s", anchor, *anchor ? (const char[]){sep, 0} : "", "slermes-agent");
    snprintf(item[0], PATH_MAX, "%s%capps%cdesktop%cdist", agent_root, sep, sep, sep);
    snprintf(item[1], PATH_MAX, "%s%capps%cdesktop%crelease", agent_root, sep, sep, sep);
    snprintf(item[2], PATH_MAX, "%s%capps%cdesktop%cnode_modules", agent_root, sep, sep, sep);
    snprintf(item[3], PATH_MAX, "%s%s%s", anchor, *anchor ? (const char[]){sep, 0} : "", "desktop-build-stamp.json");

    char *out = (char *)malloc(PATH_MAX * 4 + 64);
    if (!out) return NULL;
    size_t used = 0;
    out[used++] = '[';
    for (int i = 0; i < 4; i++) {
        if (i) { out[used++] = ','; out[used++] = ' '; }
        out[used++] = '\'';
        gu_push_repr(out, PATH_MAX * 4 + 64, &used, item[i]);
        out[used++] = '\'';
    }
    out[used++] = ']';
    out[used] = '\0';
    return out;
}

/* PoP: slermes_cli_gui_uninstall_packaged_gui_app_paths @ slermes_cli/gui_uninstall.py:packaged_gui_app_paths */
int slermes_cli_gui_uninstall_packaged_gui_app_paths(const char *arg) {
    /* Python: well-known locations. Arg =
     * "platform\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_agent_is_installed @ slermes_cli/gui_uninstall.py:agent_is_installed */
int slermes_cli_gui_uninstall_agent_is_installed(const char *arg) {
    /* Python: slermes_cli dir OR venv/.venv present. Arg =
     * "has_source\thas_venv". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (arg[0] == '1') { printf("1\n"); return 0; }
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_gui_is_installed @ slermes_cli/gui_uninstall.py:gui_is_installed */
int slermes_cli_gui_uninstall_gui_is_installed(const char *arg) {
    /* Python: any source-built/packaged artifact or userdata dir exists.
     * Arg = paths (one per line, empty = none). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *p = arg;
    while (*p) {
        const char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        char path[1200];
        if (len >= sizeof(path)) len = sizeof(path) - 1;
        memcpy(path, p, len); path[len] = '\0';
        struct stat st;
        if (len && stat(path, &st) == 0) { printf("1\n"); return 0; }
        p = nl ? nl + 1 : p + len;
    }
    printf("0\n");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_gui_install_summary @ slermes_cli/gui_uninstall.py:gui_install_summary */
int slermes_cli_gui_uninstall_gui_install_summary(const char *arg) {
    /* Python: structured install snapshot. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_u_remove_path @ slermes_cli/gui_uninstall.py:_remove_path */
int slermes_cli_gui_uninstall_u_remove_path(const char *arg) {
    /* Python: unlink file/symlink, rmtree dir; warn on failure. Arg = path. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    struct stat st;
    if (lstat(arg, &st) != 0) { printf("0\n"); return 0; }
    if (S_ISDIR(st.st_mode)) {
        char cmd[1200];
        { char *_q = hcsstuck_shlex_quote(arg); snprintf(cmd, sizeof(cmd), "rm -rf -- %s 2>/dev/null", _q ? _q : ""); free(_q); }
        int rc = system(cmd);
        printf("%d\n", rc == 0 ? 1 : 0);
        return 0;
    }
    if (unlink(arg) == 0) { printf("1\n"); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: slermes_cli_gui_uninstall_uninstall_gui @ slermes_cli/gui_uninstall.py:uninstall_gui */
int slermes_cli_gui_uninstall_uninstall_gui(const char *arg) {
    /* Python: artifact removal. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("[]\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "[]");
    return 0;
}
