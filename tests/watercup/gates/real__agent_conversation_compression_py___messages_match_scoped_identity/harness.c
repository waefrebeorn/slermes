/* gate: _messages_match_scoped_identity
 * Wired harness: calls ccflow_messages_match_scoped_identity
 * (src/agent/port_conversation_compression_flow.c) with the whole
 * JSON fixture {left, right}. The previous harness echoed the
 * fixture's own "expected" field back as the answer -- it measured
 * the fixture, not the port, under a PORTED classification.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "hermes_json.h"
extern json_t *ccflow_messages_match_scoped_identity(const json_t *in);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_messages_match_scoped_identity");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *res = fx ? ccflow_messages_match_scoped_identity(fx) : NULL;
        const char *pack = (res && res->type == JSON_BOOL && res->bool_val) ? "True" : "False";
        WCUP_VALSTR(pack);
        if (res) json_free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_messages_match_scoped_identity");
    }
    return 0;
}
