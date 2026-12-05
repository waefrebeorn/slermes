/* gate: port__agent_display_py__redact_tool_args_for_display
 *
 * Fixtures are JSON OBJECTS carrying one value per parameter:
 *   {"tool_name": "browser_type", "args": {"text": "..."}}
 * Python's signature is (tool_name: str, args: dict|None) -- args is a DICT, so a plain
 * string fixture was returned unchanged (isinstance(args, dict) is False) and the twin
 * compared a constant. The harness parses the same object and hands the port the args
 * re-serialised as JSON, which is what the port's signature takes.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *cli_agent_display__redact_tool_args_for_display(const char *tool_name, const char *args_json);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s redact <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) {
            fprintf(stderr, "bad fixture (need a JSON object): %s\n", argv[i]);
            if (err) free(err);
            return 2;
        }
        json_t *jt = json_obj_get(obj, "tool_name");
        json_t *ja = json_obj_get(obj, "args");
        const char *tool = (jt && jt->type == JSON_STRING && jt->str_val) ? jt->str_val : "";
        char *args_json = ja ? json_serialize(ja) : strdup("{}");
        char *args_text = args_json ? args_json : strdup("{}");
        WCUP_BEGIN("redact_tool_args_for_display");
        char *r = cli_agent_display__redact_tool_args_for_display(tool, args_text);
        WCUP_VALSTR(r ? r : "");
        free(r); free(args_text); json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("redact_tool_args_for_display");
    }
    return 0;
}
