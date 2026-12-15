/* gate: env_passthrough_register_ladder
 * links the REAL C port: src/tools/env_passthrough.c::cli_tools_env_passthrough_register_env_passthrough
 * LIVE twin: terminal_backends/env_passthrough.py::register_env_passthrough
 *
 * OBSERVABLE = the JSON of the REFUSED names. The reference returns exactly that so the caller can tell the
 * user which credential was refused; the port returned void, so a skill asking for a blocked provider
 * credential got no answer at all.
 *
 * What this gate used to be: c_fn "vars" (the PoP annotation token, not a symbol), PY module "tools/..." (the
 * wrong path -- it lives in terminal_backends/), and a twin whose whole observable was the constant "void".
 * Every Python cup was the same hash for every input, so the gate could not fail for a real reason.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

json_t *cli_tools_env_passthrough_register_env_passthrough(const char **names, int count);
char *json_dumps_default(const json_t *node);
void json_free(json_t *node);

/* Arity protocol: fixtures arrive as argv[2..], one CUP per fixture. */
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <fixture>...\n", argv[0]); return 2; }
    /* WCUP_BEGIN/END per FIXTURE, not once around the loop: the cup accumulates every value folded
     * between BEGIN and FINALIZE, so one BEGIN for seven fixtures produced seven different hashes for the
     * same answer -- the gate looked like seven divergences when the port was right on all seven. */
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("register_env_passthrough");
        const char *in = strcmp(argv[i], "NULL") == 0 ? "" : argv[i];
        const char *names[1];
        names[0] = in;
        json_t *refused = cli_tools_env_passthrough_register_env_passthrough(names, 1);
        char *js = refused ? json_dumps_default(refused) : NULL;
        WCUP_VALSTR(js ? js : "[]");
        if (js) free(js);
        if (refused) json_free(refused);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("register_env_passthrough");
    }
    return 0;
}
