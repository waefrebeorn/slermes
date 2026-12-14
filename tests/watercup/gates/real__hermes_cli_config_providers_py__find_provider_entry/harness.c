/* gate: real__hermes_cli_config_providers_py__find_provider_entry
 * links the REAL C port: src/hermes_cli/config_gaps.c::find_provider_entry
 *   (was `return strdup("{}")` -- a constant -- before this gate existed).
 * LIVE twin: hermes_cli/config_providers.py::find_provider_entry
 * Input argv: one fixture per arg, a JSON object {"providers": <any>, "key": <any>}.
 * Cup: ["stored_key", {...}] or null.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *find_provider_entry(const char *providers_json, const char *key);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("find_provider_entry");
        char *p_text = NULL;
        const char *key = NULL;
        char keybuf[256];
        json_t *fx = json_parse(argv[i], NULL);
        if (fx && fx->type == JSON_OBJECT) {
            json_t *p = json_obj_get(fx, "providers");
            if (p) p_text = json_dumps_default(p);
            json_t *k = json_obj_get(fx, "key");
            if (k && k->type == JSON_STRING && k->str_val) {
                snprintf(keybuf, sizeof keybuf, "%s", k->str_val);
                key = keybuf;
            }
        }
        char *r = find_provider_entry(p_text, key);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        if (p_text) free(p_text);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("find_provider_entry");
    }
    return 0;
}
