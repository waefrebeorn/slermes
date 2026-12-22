/* gate: _is_litellm_route
 * Wired harness: calls agent_runtime_helpers__is_litellm_route
 * (agent_runtime_helpers.c). The previous harness echoed the
 * fixture expected field. Argument resolution mirrors the twin
 * (falsy provider -> "litellm-proxy", falsy base_url ->
 * "https://api.example.com"); result renders Python True/False.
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
extern bool agent_runtime_helpers__is_litellm_route(const char *provider_lower, const char *base_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_litellm_route");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "provider_lower") : NULL;
        const char *provider = (pv && pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ? pv->str_val : "litellm-proxy";
        json_t *bv = fx ? json_obj_get(fx, "base_url") : NULL;
        const char *base = (bv && bv->type == JSON_STRING && bv->str_val && bv->str_val[0]) ? bv->str_val : "https://api.example.com";
        WCUP_VALSTR(agent_runtime_helpers__is_litellm_route(provider, base) ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_litellm_route");
    }
    return 0;
}
