/* gate: real__agent_acp_openai_bridge_py__tool_specs_from_openai_tools
 * links the REAL C port: src/agent/acp_openai_bridge.c::tool_specs_from_openai_tools
 *   (was `return strdup("[]")` -- a constant -- before this gate existed).
 * LIVE twin: agent/acp_openai_bridge.py::tool_specs_from_openai_tools
 *
 * Input argv: one fixture per arg, each a JSON object {"tools": <any>, "allowlist": <array|null>}.
 * The port takes the tools payload as JSON TEXT, so the harness re-serialises the "tools" member and
 * passes the allowlist as text too (or NULL when the member is absent/null).
 * Cup: the returned JSON text, exactly as the twin folds json.dumps of its list.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *tool_specs_from_openai_tools(const char *tools_json, const char *allowlist_json);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("tool_specs_from_openai_tools");
        json_t *fx = json_parse(argv[i], NULL);
        char *tools_text = NULL;
        char *allow_text = NULL;
        if (fx && fx->type == JSON_OBJECT) {
            json_t *t = json_obj_get(fx, "tools");
            if (t) tools_text = json_dumps_default(t);
            json_t *a = json_obj_get(fx, "allowlist");
            if (a && a->type == JSON_ARRAY) allow_text = json_dumps_default(a);
        }
        char *r = tool_specs_from_openai_tools(tools_text, allow_text);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        if (tools_text) free(tools_text);
        if (allow_text) free(allow_text);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("tool_specs_from_openai_tools");
    }
    return 0;
}
