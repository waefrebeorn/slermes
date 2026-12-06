/* gate: _msg_has_payload
 *
 * The C entry takes a parsed JSON object (json_t*), so the fixture IS the argument -- no encoding guesswork.
 * The decisive case is a Codex turn that persists content:"" while the text lives in codex_message_items:
 * the structural checks must still run, or a designed-empty turn is rewritten.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern bool msg_has_payload(const json_t *msg);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <msg json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        json_t *msg = json_parse(argv[i], NULL);
        WCUP_BEGIN("_msg_has_payload");
        bool res = msg_has_payload(msg);
        WCUP_VALSTR(res ? "1" : "0");
        if (msg) json_free(msg);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_msg_has_payload");
    }
    return 0;
}
