/* gate: _extract_message — the body message candidates, in Python's order.
 * Fixture: {"error": "<str(error)>", "body": {...}}
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *ec_extract_message(const char *error_str, const char *body_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _extract_message <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_message");
        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "";
        char *owned = NULL;
        if (in && in->type == JSON_OBJECT) {
            const char *estr = json_get_str(in, "error", "");
            json_t *body = json_obj_get(in, "body");
            char *btxt = body ? json_dumps_default(body) : NULL;
            owned = ec_extract_message(estr, btxt ? btxt : "{}");
            free(btxt);
            if (owned) res = owned;
        }
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_message");
        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
