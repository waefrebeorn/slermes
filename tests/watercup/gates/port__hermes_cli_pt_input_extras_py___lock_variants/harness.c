/* gate: port__hermes_cli_pt_input_extras_py___lock_variants -- port of pt_input_extras.py::_lock_variants
 *
 * Python returns tuple(modifier + off for off in _LOCK_BIT_OFFSETS) where the offsets are
 * (0, 64, 128, 192) -- base, +CapsLock, +NumLock, +both, xterm's modifier encoding.
 *
 * The gate had been bound to hermes_cli_pt_input_extras_lock_variants in partial_compress.c, which
 * ignored its argument and returned an EMPTY json array under a PoP comment claiming the port. Constant
 * cup, five fixtures, all "divergent". The real implementation is pti_lock_variants in
 * port_pt_input_extras.c; the stub there now delegates to the same offsets.
 *
 * The twin serialises with json.dumps(separators=(",", ":")), so the cup value is [a,b,c,d].
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern int *pti_lock_variants(int modifier);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s pti_lock_variants <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("pti_lock_variants");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    int *v = pti_lock_variants((int)strtol(argv[i], NULL, 10));
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    char buf[128];
    if (!v) snprintf(buf, sizeof(buf), "null");
    else snprintf(buf, sizeof(buf), "[%d,%d,%d,%d]", v[0], v[1], v[2], v[3]);
    free(v);
    WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("pti_lock_variants");
    }
    return 0;
}
