
/* Water-cup harness: _called_process_error_is_python_dep_install.
 * Fixture = the argv0 text that the reference turns into a CalledProcessError cmd. Both sides must
 * answer the same boolean, including the backslash-normalisation and the ".exe" case. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern bool upd_called_process_error_is_python_dep_install_str(const char *cmd_text);

static int b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0; int v = 0, bits = 0;
    for (const char *p = in; *p && o + 1 < cap; p++) {
        const char *q = strchr(T, *p);
        if (!q) break;
        v = (v << 6) | (int)(q - T); bits += 6;
        if (bits >= 8) { bits -= 8; out[o++] = (char)((v >> bits) & 0xFF); }
    }
    out[o] = '\0';
    return (int)o;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <raw> <b64>\n", argv[0]); return 2; }
    /* The runner passes EVERY fixture as one argv, so the harness must emit one cup per input. */
    static char text[8192];
    for (int a = 2; a < argc; a++) {
    WCUP_BEGIN("upd_called_process_error_is_python_dep_install");   /* per INPUT: a single BEGIN for the whole
                                                      * argv accumulates every fixture into one cup */
    b64d(argv[a], text, sizeof text);
    char *cmd[2]; cmd[0] = text; cmd[1] = NULL;
    bool got = upd_called_process_error_is_python_dep_install_str(text);
    char cupbuf[16];
    snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
    if (getenv("DEP_DBG")) fprintf(stderr, "TXT[%s] argv0=[%s]\n", cupbuf, text);
    WCUP_VALSTR(cupbuf);
    char cup[64];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("upd_called_process_error_is_python_dep_install");
    }
    return 0;
}
