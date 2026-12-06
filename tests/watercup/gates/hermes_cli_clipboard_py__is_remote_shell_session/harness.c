/* gate: hermes_cli_clipboard_py__is_remote_shell_session
 *
 * LIVE: bool(env.get(SSH_CONNECTION) or env.get(SSH_TTY) or env.get(SSH_CLIENT))
 * Fixture names select which env vars are set (empty string counts unset).
 * The C port reads the real environment, so the harness sets/unsets per
 * fixture; the twin passes the equivalent dict explicitly.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern int clipboard_is_remote_shell_session(const char *arg);

static void set_env(const char *k, const char *v) {
#ifdef _WIN32
    _putenv_s(k, v);
#else
    setenv(k, v, 1);
#endif
}

static void clear_env(const char *k) {
#ifdef _WIN32
    _putenv_s(k, "");
#else
    unsetenv(k);
#endif
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s clipboard_is_remote_shell_session <fixture>...\n", argv[0]); return 2; }
    int i;
    for (i = 2; i < argc; i++) {
        const char *m = argv[i];
        clear_env("SSH_CONNECTION");
        clear_env("SSH_TTY");
        clear_env("SSH_CLIENT");
        if (strcmp(m, "conn") == 0) set_env("SSH_CONNECTION", "1.2.3.4 1 5.6.7.8 22");
        else if (strcmp(m, "tty") == 0) set_env("SSH_TTY", "/dev/pts/3");
        else if (strcmp(m, "client") == 0) set_env("SSH_CLIENT", "1.2.3.4 1 22");
        else if (strcmp(m, "empty-conn") == 0) set_env("SSH_CONNECTION", "");
        else if (strcmp(m, "all") == 0) {
            set_env("SSH_CONNECTION", "1.2.3.4 1 5.6.7.8 22");
            set_env("SSH_TTY", "/dev/pts/3");
            set_env("SSH_CLIENT", "1.2.3.4 1 22");
        }
        WCUP_BEGIN("clipboard_is_remote_shell_session");
        fflush(stdout);
        int save_out = dup(1);
        FILE *dn = fopen("/dev/null", "w");
        if (dn) dup2(fileno(dn), 1);
        int result = clipboard_is_remote_shell_session(NULL);
        fflush(stdout);
        if (dn) { dup2(save_out, 1); fclose(dn); close(save_out); }
        WCUP_VALSTR(result ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("clipboard_is_remote_shell_session");
    }
    return 0;
}
