/* gate: real__agent_model_metadata_py___endpoint_scoped_context_length
 *
 * Fixture: {"model":"...","base_url":"..."}. Prints the confirmed window or NONE.
 *
 * The claim is endpoint-scoped, so the guards carry the meaning: https only, port absent or 443,
 * no credentials, no query, no fragment, host lowercased, path compared case-sensitively with a
 * trailing slash stripped. A port that urlparse cannot parse (non-numeric, >65535) is None, not
 * "no port".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern long mm_endpoint_scoped_context_length(const char *model, const char *base_url);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness _endpoint_scoped_context_length <{\"model\":..,\"base_url\":..}>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_endpoint_scoped_context_length");
        json_t *spec = json_parse(argv[i], NULL);
        long ctx = mm_endpoint_scoped_context_length(spec ? json_get_str(spec, "model", "") : "",
                                                    spec ? json_get_str(spec, "base_url", "") : "");
        char buf[64];
        if (ctx > 0) snprintf(buf, sizeof buf, "%ld", ctx); else snprintf(buf, sizeof buf, "NONE");
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("_endpoint_scoped_context_length");
    }
    return 0;
}
