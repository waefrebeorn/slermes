/* gate: real__agent_acp_openai_bridge_py__render_tool_bridge_sections
 * links the REAL C port: src/agent/acp_openai_bridge.c::render_tool_bridge_sections
 *   (was `char *render_tool_bridge_sections(void) { return strdup(""); }` -- no prompt section at all).
 * LIVE twin: agent/acp_openai_bridge.py::render_tool_bridge_sections
 *
 * Input argv: one fixture per arg, a JSON object {"tools": <any>, "tool_choice": <any>, "allowlist": <array|null>}.
 * "tool_choice" absent or null means Python None (no hint section). Fixtures use \uXXXX escapes so non-ASCII
 * survives argv; json_parse decodes them, and the port then emits raw UTF-8 (ensure_ascii=False), which is
 * what the twin folds too.
 * Cup: the returned JSON array of section strings.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *render_tool_bridge_sections(const char *tools_json, const char *tool_choice_json,
                                  const char *allowlist_json);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("render_tool_bridge_sections");
        json_t *fx = json_parse(argv[i], NULL);
        char *tools_text = NULL, *tc_text = NULL, *al_text = NULL;
        if (fx && fx->type == JSON_OBJECT) {
            json_t *t = json_obj_get(fx, "tools");
            if (t && t->type != JSON_NULL) tools_text = json_dumps_default(t);
            json_t *tc = json_obj_get(fx, "tool_choice");
            if (tc && tc->type != JSON_NULL) tc_text = json_dumps_default(tc);
            json_t *al = json_obj_get(fx, "allowlist");
            if (al && al->type == JSON_ARRAY) al_text = json_dumps_default(al);
        }
        char *r = render_tool_bridge_sections(tools_text, tc_text, al_text);
        WCUP_VALSTR(r ? r : "");
        if (r) free(r);
        free(tools_text); free(tc_text); free(al_text);
        if (fx) json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("render_tool_bridge_sections");
    }
    return 0;
}
