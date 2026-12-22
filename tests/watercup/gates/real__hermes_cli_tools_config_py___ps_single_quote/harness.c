/* gate: real__hermes_cli_tools_config_py___ps_single_quote
 * Calls the C port with the fixture's JSON string value (the runner passes the fixture text
 * verbatim, so the value is json_parse()d out of it) and cups the returned string.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *_ps_single_quote(const char *value);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *v = json_node_is_string(fx) ? json_node_get_string(fx) : "";
        WCUP_BEGIN("_ps_single_quote");
        char *r = _ps_single_quote(v);
        WCUP_VALSTR(r ? r : "");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_ps_single_quote");
        if (fx) json_free(fx);
        free(err);
    }
    return 0;
}
