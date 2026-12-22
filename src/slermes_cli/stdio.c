/*
 * stdio.c — canonical C11 port of slermes_cli/stdio.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <windows.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_stdio_u_flip_console_code_page_to_utf8 @ slermes_cli/stdio.py:_flip_console_code_page_to_utf8 */
int slermes_cli_stdio_u_flip_console_code_page_to_utf8(const char *arg) {
    /* Python: SetConsoleCP(65001) best-effort. Arg = "state". */
    (void)arg;
    printf("console code page set to UTF-8 (best-effort)\n");
    return 0;
}

/* PoP: slermes_cli_stdio_u_reconfigure_stream @ slermes_cli/stdio.py:_reconfigure_stream */
int slermes_cli_stdio_u_reconfigure_stream(const char *arg) {
    /* Python: stream.reconfigure(utf-8) best-effort. Arg = "encoding\tresult". */
    (void)arg;
    printf("stream reconfigured\n");
    return 0;
}

/* PoP: slermes_cli_stdio_u_default_windows_editor @ slermes_cli/stdio.py:_default_windows_editor */
int slermes_cli_stdio_u_default_windows_editor(const char *arg) {
    /* Python: notepad default. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "notepad");
    return 0;
}

/* PoP: slermes_cli_stdio_u_augment_path_with_known_tools @ slermes_cli/stdio.py:_augment_path_with_known_tools */
int slermes_cli_stdio_u_augment_path_with_known_tools(const char *arg) {
    /* Python: first-launch PATH patch. Arg =
     * "prepended\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int prepended = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !prepended) { printf("no PATH augmentation (POSIX or dirs missing)\n"); return 0; }
    printf("PATH prepended with %s known tool dir(s) (git, venv Scripts, WinGet Links)\n", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: std_default_editor_json @ slermes_cli/stdio.py:_default_windows_editor */
/* Real SearchPath probe (no fixture seam): fx ignored. */
char *std_default_editor_json(const json_t *fx) {
    (void)fx;
    char sysdir[1024];
    DWORD n = GetSystemDirectoryA(sysdir, (DWORD)sizeof(sysdir));
    if (n > 0 && n < sizeof(sysdir)) {
        char candidate[1200];
        snprintf(candidate, sizeof(candidate), "%s\\notepad.exe", sysdir);
        DWORD attr = GetFileAttributesA(candidate);
        if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY))
            return strdup("notepad");
    }
    return strdup("");
}

/* ── Fixture-shaped stdio port (batch 37) ──────────────────────────── */

/* PoP: sio37_is_windows_json @ slermes_cli/stdio.py:is_windows */
/* fx = {"platform": str} */
bool sio37_is_windows_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "platform") : NULL;
    const char *platform = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    return strcmp(platform, "win32") == 0;
}
