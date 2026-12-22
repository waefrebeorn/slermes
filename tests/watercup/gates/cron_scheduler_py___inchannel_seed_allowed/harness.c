/* gate: cron_scheduler_py___inchannel_seed_allowed
 * Wired harness (was a GAP sentinel; port inchannel_seed_allowed in
 * src/cron/scheduler_gaps.c exists). Input is a JSON object
 * {"is_dm":bool,"user_id":string|null} per the twin walker's
 * JSON-object convention; the twin's bogus no-arg call() override
 * (claimed LIVE takes no arguments; the fn is kw-only required)
 * was removed so the shared walker passes the fields through.
 * Python answers bool(is_dm or user_id) rendered 1/0 by the twin
 * norm; the harness emits the same 1/0 token.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "slermes_json.h"
#include "watercup.h"

extern int inchannel_seed_allowed(int is_dm, const char *user_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _inchannel_seed_allowed <json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_inchannel_seed_allowed");
        char *err = NULL;
        json_t *doc = json_parse(argv[i], &err);
        int is_dm = doc ? (json_get_bool(doc, "is_dm", false) ? 1 : 0) : 0;
        const char *user_id = NULL;
        if (doc) {
            json_t *uv = json_obj_get(doc, "user_id");
            if (uv && uv->type == JSON_STRING) user_id = uv->str_val;
        }
        int result = inchannel_seed_allowed(is_dm, user_id);
        WCUP_VALSTR(result ? "1" : "0");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        puts(cup);
        WCUP_END("_inchannel_seed_allowed");
        if (doc) json_free(doc);
        if (err) free(err);
    }
    return 0;
}
