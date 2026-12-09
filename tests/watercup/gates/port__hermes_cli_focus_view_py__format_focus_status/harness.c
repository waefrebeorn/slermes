/* gate: port__hermes_cli_focus_view_py__format_focus_status — traced copy of fv_format_focus_status (scalar_multi) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern char * fv_format_focus_status(bool enabled, const char *configured_mode_str,
                              bool mode_is_bool, bool mode_bool_val);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s fv_format_focus_status <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("fv_format_focus_status");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    /* LIVE Python signature: format_focus_status(enabled: bool, configured_mode: object).
     * The C models `object` as (char *str, bool is_bool, bool bool_val). The old harness passed the
     * literal argv text as the string and 0/0 for the bool pair -- strtol("True") and strtol("False")
     * are both 0 -- so the normaliser fell through to its "all" default on EVERY fixture and the two
     * cups collapsed to one. Model the fixture as the bool it is. */
    /* The runner CROSSES arguments: parameter j of fixture i is taken from
     * argv[2 + (i - 2 + j) % n], and watercup_twin_runtime._coerce_param applies
     * the same rule on the Python side. So the mode for this row is the NEXT
     * fixture entry, not this one -- passing this one agreed with nothing.
     * Comparisons are case-insensitive because the fixtures come straight from
     * JSON ("true"), which strcmp("True") rejected: the parameter read as false
     * while the twin's _coerce_param read it as true. */
    int idx = i - 2;
    int n_in = argc - 2;
    const char *mode_txt = argv[2 + (idx + 1) % (n_in > 0 ? n_in : 1)];
    bool enabled = (strcmp(argv[i], "True") == 0) || (strcmp(argv[i], "true") == 0) ||
                   (strtol(argv[i], NULL, 10) != 0);
    bool mode_is_bool = (strcmp(mode_txt, "True") == 0) || (strcmp(mode_txt, "true") == 0) ||
                        (strcmp(mode_txt, "False") == 0) || (strcmp(mode_txt, "false") == 0) ||
                        (strcmp(mode_txt, "1") == 0) || (strcmp(mode_txt, "0") == 0);
    bool mode_bool_val = (strcmp(mode_txt, "True") == 0) || (strcmp(mode_txt, "true") == 0) ||
                         (strcmp(mode_txt, "1") == 0);
    char * result = fv_format_focus_status(enabled, mode_is_bool ? "" : argv[i],
                                           mode_is_bool, mode_bool_val);
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    /* NOT buf[32]: these messages are ~100 chars, and the old 32-byte snprintf silently truncated the
     * cup to 31 characters. The C text was byte-identical to LIVE Python the whole time -- the gate was
     * hashing a truncation. Pass the string straight through. */
    (void)0;
    WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("fv_format_focus_status");
    }
    return 0;
}
