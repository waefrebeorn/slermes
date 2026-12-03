/* gate: real__gateway_hosted_rooms_py___validate_actor — _validate_actor against hosted_rooms_actor.c
 *
 * Fixture shape: {"value": {...actor...}, "kind": "message.user"}. The C signature takes the actor as
 * JSON text plus the event kind, which is exactly the two arguments Python sees.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *validate_actor(const char *value, const char *kind);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _validate_actor <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_validate_actor");

        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "";
        char *owned = NULL;

        if (in && in->type == JSON_OBJECT) {
            json_t *val = json_obj_get(in, "value");
            const char *kind = json_get_str(in, "kind", "");
            char *vtxt = val ? json_dumps_default(val) : NULL;
            owned = validate_actor(vtxt ? vtxt : "null", kind);
            free(vtxt);
            if (owned) res = owned;
        }

        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_validate_actor");

        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
