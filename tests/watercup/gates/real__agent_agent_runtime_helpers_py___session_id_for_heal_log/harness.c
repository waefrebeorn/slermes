/* gate: _session_id_for_heal_log
 * Wired harness: sets the C logger session context the way the
 * twin stubs hermes_logging._session_context.session_id, then
 * calls session_id_for_heal_log (agent_runtime_helpers_gaps.c).
 * The previous harness echoed the fixture expected field.
 * Session resolution mirrors the twin: falsy session_id ->
 * "sess9"; a numeric id is materialized via its JSON text
 * (Python str(123) == "123").
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
#include "hermes_logger.h"
extern char *session_id_for_heal_log(void);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_session_id_for_heal_log");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "session_id") : NULL;
        char *owned = NULL;
        const char *sid = "sess9";
        if (sv && sv->type == JSON_STRING && sv->str_val && sv->str_val[0]) {
            sid = sv->str_val;
        } else if (sv && sv->type == JSON_NUMBER) {
            owned = json_serialize(sv);
            if (owned && owned[0]) sid = owned;
        }
        hermes_log_set_context(sid, NULL, NULL, -1);
        char *res = session_id_for_heal_log();
        WCUP_VALSTR(res ? res : "");
        free(res);
        free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_session_id_for_heal_log");
    }
    return 0;
}
