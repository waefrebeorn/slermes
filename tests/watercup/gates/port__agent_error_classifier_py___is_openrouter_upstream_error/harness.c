/* gate: _is_openrouter_upstream_error — the wrapper test over the parsed body.
 * Fixture: {"body": {...}, "provider": "openrouter"}
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int ec_is_openrouter_upstream_error(const char *body_json, const char *provider);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _is_openrouter_upstream_error <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_openrouter_upstream_error");
        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "False";
        if (in && in->type == JSON_OBJECT) {
            json_t *body = json_obj_get(in, "body");
            char *btxt = body ? json_dumps_default(body) : NULL;
            if (ec_is_openrouter_upstream_error(btxt ? btxt : "{}", json_get_str(in, "provider", "")))
                res = "True";
            free(btxt);
        }
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_openrouter_upstream_error");
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
