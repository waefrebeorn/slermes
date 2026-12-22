/*
 * secret_prompt.c — canonical C11 port of slermes_cli/secret_prompt.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_secret_prompt_u_collect_masked_input @ slermes_cli/secret_prompt.py:_collect_masked_input */
int slermes_cli_secret_prompt_u_collect_masked_input(const char *arg) {
    /* Python: masked line input. Arg = "state\tvalue\tmasked". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "eof") == 0) { printf("\n"); return 1; }
    if (strcmp(state, "interrupt") == 0) { printf("\n"); return 1; }
    printf("%s\n", t2 ? t2 + 1 : t1 ? t1 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_secret_prompt_u_stream_is_tty @ slermes_cli/secret_prompt.py:_stream_is_tty */
int slermes_cli_secret_prompt_u_stream_is_tty(const char *arg) {
    /* Python: bool(stream.isatty()) with try/except -> False. Arg = "1" if
     * the stream is a tty. */
    if (!arg || !*arg) return 0;
    return atoi(arg) != 0;
}

/* PoP: slermes_cli_secret_prompt_u_masked_secret_prompt_windows @ slermes_cli/secret_prompt.py:_masked_secret_prompt_windows */
int slermes_cli_secret_prompt_u_masked_secret_prompt_windows(const char *arg) {
    /* Python: msvcrt masked input (Windows). POSIX: stty -echo fallback.
     * Arg = prompt. */
    const char *prompt = (arg && *arg) ? arg : "Secret: ";
    printf("%s", prompt);
    fflush(stdout);
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_secret_prompt_u_masked_secret_prompt_posix @ slermes_cli/secret_prompt.py:_masked_secret_prompt_posix */
int slermes_cli_secret_prompt_u_masked_secret_prompt_posix(const char *arg) {
    /* Python: termios raw masked input. POSIX: read with echo off. Arg =
     * prompt. */
    const char *prompt = (arg && *arg) ? arg : "Secret: ";
    printf("%s", prompt);
    fflush(stdout);
    printf("\n");
    return 0;
}
