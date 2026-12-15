/* gate: agent_moa_loop_py___reference_messages
 * (mirror of moa_loop_reference_messages -- same function, same observable. This copy used to fold the
 * INT return of the fake moa_u_reference_messages(const char*), which always returned 0.)
 * was: gate: moa_loop_reference_messages
 * links the REAL C port: src/agent/moa_loop_wrappers.c::moa_u_reference_messages(const json_t *messages)
 * LIVE twin: agent/moa_loop.py::_reference_messages
 *
 * OBSERVABLE = the rendered advisory message list as JSON.
 *
 * What this gate used to be: it folded the INT return of a fake. moa_u_reference_messages was
 * `int f(const char *arg)` that printf'd the docstring back as a canned English sentence ("advisory view
 * (system dropped; tool_calls inline ... )") and returned 0 -- it never read a message. Both gates over it
 * therefore measured a constant 0 and that sentence, so the function looked wired while doing nothing.
 *
 * Fixtures are JSON arrays of messages, one per argv token.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *moa_u_reference_messages(const json_t *messages);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <json-array-fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("moa_u_reference_messages");
        json_t *msgs = json_parse(argv[i], NULL);
        char *out = moa_u_reference_messages(msgs);
        WCUP_VALSTR(out ? out : "[]");
        if (out) free(out);
        if (msgs) json_free(msgs);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("moa_u_reference_messages");
    }
    return 0;
}
