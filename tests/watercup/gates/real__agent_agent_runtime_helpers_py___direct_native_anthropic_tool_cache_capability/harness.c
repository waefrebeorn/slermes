/* gate: _direct_native_anthropic_tool_cache_capability
 * Wired harness: calls direct_native_anthropic_tool_cache_capability
 * (agent_runtime_pure.c) with provider/model NULL (the twin passes
 * no kwargs, so effective values come from the agent fields).
 * The previous harness echoed the fixture expected field.
 * Argument resolution mirrors the twin (falsy base_url ->
 * "https://api.anthropic.com", falsy api_mode ->
 * "anthropic_messages"); result renders Python True/False.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool direct_native_anthropic_tool_cache_capability(const char *provider, const char *base_url, const char *api_mode, const char *model);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_direct_native_anthropic_tool_cache_capability");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *bv = fx ? json_obj_get(fx, "base_url") : NULL;
        const char *base = (bv && bv->type == JSON_STRING && bv->str_val && bv->str_val[0]) ? bv->str_val : "https://api.anthropic.com";
        json_t *av = fx ? json_obj_get(fx, "api_mode") : NULL;
        const char *mode = (av && av->type == JSON_STRING && av->str_val && av->str_val[0]) ? av->str_val : "anthropic_messages";
        WCUP_VALSTR(direct_native_anthropic_tool_cache_capability(NULL, base, mode, NULL) ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_direct_native_anthropic_tool_cache_capability");
    }
    return 0;
}
