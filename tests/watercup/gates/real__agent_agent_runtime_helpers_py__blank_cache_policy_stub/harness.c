/* gate: blank_cache_policy_stub
 * Wired harness: calls blank_cache_policy_stub
 * (agent_runtime_pure.c) and renders the twin projection
 * provider|model|_cache_disabled. The previous harness echoed
 * the fixture expected field. Disabled resolution mirrors the
 * twin: absent key -> True, bool -> itself, null -> False.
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
#include "agent_runtime_pure.h"
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("blank_cache_policy_stub");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *dv = fx ? json_obj_get(fx, "cache_disabled") : NULL;
        int disabled = 1;
        if (dv && dv->type == JSON_BOOL) disabled = dv->bool_val ? 1 : 0;
        else if (dv && dv->type == JSON_NULL) disabled = 0;
        else if (dv && dv->type == JSON_NUMBER) disabled = dv->num_val != 0;
        struct cache_policy_stub *stub = blank_cache_policy_stub(disabled != 0);
        char buf[512];
        snprintf(buf, sizeof(buf), "%s|%s|%s",
                 cache_policy_stub_provider(stub) ? cache_policy_stub_provider(stub) : "?",
                 cache_policy_stub_model(stub) ? cache_policy_stub_model(stub) : "?",
                 cache_policy_stub_disabled(stub) ? "True" : "False");
        WCUP_VALSTR(buf);
        cache_policy_stub_free(stub);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("blank_cache_policy_stub");
    }
    return 0;
}
