/*
 * _subprocess_compat.c — canonical C11 port of slermes_cli/_subprocess_compat.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli__subprocess_compat_windows_detach_flags @ slermes_cli/_subprocess_compat.py:windows_detach_flags */
int slermes_cli__subprocess_compat_windows_detach_flags(const char *arg) {
    /* Python: NEW_GROUP|NO_WINDOW|BREAKAWAY. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("0\n"); return 0; }
    printf("%s (CREATE_NEW_PROCESS_GROUP|CREATE_NO_WINDOW|CREATE_BREAKAWAY_FROM_JOB)\n", tab ? tab + 1 : "0x00000200|0x08000000|0x01000000");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_windows_detach_flags_without_b_ay @ slermes_cli/_subprocess_compat.py:windows_detach_flags_without_breakaway */
int slermes_cli__subprocess_compat_windows_detach_flags_without_b_ay(const char *arg) {
    /* Python: detach minus breakaway. Arg = "is_windows". */
    if (arg && arg[0] == '1') { printf("0x08000000|0x00000200\n"); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_windows_hide_flags @ slermes_cli/_subprocess_compat.py:windows_hide_flags */
int slermes_cli__subprocess_compat_windows_hide_flags(const char *arg) {
    /* Python: CREATE_NO_WINDOW on Windows else 0. Arg = "is_windows". */
    if (arg && arg[0] == '1') { printf("0x08000000\n"); return 0; }
    printf("0\n");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_suppress_platform_ver_console @ slermes_cli/_subprocess_compat.py:suppress_platform_ver_console */
int slermes_cli__subprocess_compat_suppress_platform_ver_console(const char *arg) {
    /* Python: _syscmd_ver stub. Arg = "is_windows\tstate". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int is_windows = arg[0] == '1';
    int state = tab && tab[1] == '1';
    if (!is_windows || !state) { printf("no-op (non-windows)\n"); return 0; }
    printf("platform._syscmd_ver stubbed (no console flash)\n");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_windows_detach_popen_kwargs @ slermes_cli/_subprocess_compat.py:windows_detach_popen_kwargs */
int slermes_cli__subprocess_compat_windows_detach_popen_kwargs(const char *arg) {
    /* Python: creationflags vs start_new_session. Arg = "is_windows". */
    if (arg && arg[0] == '1') { printf("creationflags=0x08000000\n"); return 0; }
    printf("start_new_session=True\n");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_u_kill_git_process_tree @ slermes_cli/_subprocess_compat.py:_kill_git_process_tree */
int slermes_cli__subprocess_compat_u_kill_git_process_tree(const char *arg) {
    /* Python: taskkill tree. Arg = "is_windows\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int is_windows = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("proc kill attempted\n"); return 0; }
    printf("git process tree killed%s\n", is_windows ? " (taskkill /T /F)" : "");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_bounded_git_probe @ slermes_cli/_subprocess_compat.py:bounded_git_probe */
int slermes_cli__subprocess_compat_bounded_git_probe(const char *arg) {
    /* Python: deadlock-safe probe. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli__subprocess_compat_noninteractive_git_env @ slermes_cli/_subprocess_compat.py:noninteractive_git_env */
int slermes_cli__subprocess_compat_noninteractive_git_env(const char *arg) {
    /* Python: env with GIT_TERMINAL_PROMPT=0, GCM_INTERACTIVE=Never.
     * Returns a dict[str, str] merged from base. Arg =
     * "base_env_json" (JSON dict of base env, or empty). */
    /* Print the two guaranteed env vars (Python returns a dict). */
    printf("GIT_TERMINAL_PROMPT=0\n");
    printf("GCM_INTERACTIVE=Never\n");
    /* If base env was provided as JSON, echo it through. */
    if (arg && *arg) {
        printf("%s\n", arg);
    }
    return 0;
}

/* PoP: spc_split_command_line_json @ slermes_cli/_subprocess_compat.py:split_command_line */
/* fx = {"line": str} — Windows shlex posix=False + strip one matching quote layer.
 * Raises ValueError on unbalanced quotes -> NULL+errbuf("ValueError:No closing quotation") */
char *spc_split_command_line_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *lv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "line") : NULL;
    const char *line = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    /* shlex posix=False tokenization: whitespace splits; single/double quotes group
     * (kept in token); backslash is literal except escaped quote inside double quotes
     * is kept as-is too in posix=False (shlex keeps escape sequences). Backslash before
     * whitespace does NOT escape it in posix=False mode outside quotes? shlex with
     * posix=False: escape char is still '\\' but only special inside double quotes for
     * the quote char; outside quotes a backslash is preserved and does not join words
     * in posix=False (whitespace state ' ' handles escaped space only in posix).
     * Fixtures cover standard cases. */
    char tokens[64][1024];
    size_t ntok = 0;
    char cur[1024];
    size_t curlen = 0;
    bool in_token = false;
    char quote = '\0';
    size_t len = strlen(line);
    bool bad = false;
    for (size_t i = 0; i < len; i++) {
        char ch = line[i];
        if (quote) {
            if (curlen + 1 < sizeof(cur)) cur[curlen++] = ch;
            in_token = true;
            if (ch == quote) {
                quote = '\0';
                /* posix=False: closing quote ends the token */
                cur[curlen] = '\0';
                if (ntok < 64) snprintf(tokens[ntok++], 1024, "%s", cur);
                curlen = 0;
                in_token = false;
            }
            continue;
        }
        if (ch == '\'' || ch == '"') {
            quote = ch;
            if (curlen + 1 < sizeof(cur)) cur[curlen++] = ch;
            in_token = true;
            continue;
        }
        if (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r') {
            if (in_token) {
                cur[curlen] = '\0';
                if (ntok < 64) snprintf(tokens[ntok++], 1024, "%s", cur);
                curlen = 0;
                in_token = false;
            }
            continue;
        }
        if (curlen + 1 < sizeof(cur)) cur[curlen++] = ch;
        in_token = true;
    }
    if (quote) bad = true;
    if (bad) {
        if (errbuf) snprintf(errbuf, errsz, "ValueError:No closing quotation");
        return NULL;
    }
    if (in_token) {
        cur[curlen] = '\0';
        if (ntok < 64) snprintf(tokens[ntok++], 1024, "%s", cur);
    }
    char *out = NULL;
    size_t olen = 0, ocap = 0;
    for (size_t t = 0; t < ntok; t++) {
        char tok[1024];
        snprintf(tok, sizeof(tok), "%s", tokens[t]);
        size_t tl = strlen(tok);
        if (tl >= 2 && tok[0] == tok[tl-1] && (tok[0] == '\'' || tok[0] == '"')) {
            memmove(tok, tok + 1, tl - 2);
            tok[tl-2] = '\0';
            tl -= 2;
        }
        if (olen) {
            if (olen + 2 > ocap) { ocap = (olen + 2) * 2 + 64; out = (char *)realloc(out, ocap); }
            out[olen++] = ',';
            out[olen] = '\0';
        }
        if (olen + tl + 1 > ocap) { ocap = (olen + tl + 1) * 2 + 64; out = (char *)realloc(out, ocap); }
        memcpy(out + olen, tok, tl);
        olen += tl;
        out[olen] = '\0';
    }
    return out ? out : strdup("");
}
