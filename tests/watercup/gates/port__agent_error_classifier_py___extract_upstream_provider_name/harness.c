/* gate: _extract_upstream_provider_name — metadata.provider_name, stripped, else None.
 * Fixture: {"body": {...}}
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *ec_extract_upstream_provider_name(const char *body_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _extract_upstream_provider_name <fixture-json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_upstream_provider_name");
        char *err = NULL;
        json_t *in = json_parse(argv[i], &err);
        const char *res = "<null>";
        char *owned = NULL;
        if (in && in->type == JSON_OBJECT) {
            json_t *body = json_obj_get(in, "body");
            char *btxt = body ? json_dumps_default(body) : NULL;
            owned = ec_extract_upstream_provider_name(btxt ? btxt : "{}");
            free(btxt);
            if (owned) res = owned;
        }
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_upstream_provider_name");
        free(owned);
        if (in) json_free(in);
        free(err);
    }
    return 0;
}
