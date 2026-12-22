/* gate: _is_oauth_token
 * Wired harness: calls is_oauth_token (provider_anthropic.c).
 * The previous harness echoed the fixture expected field.
 * Key resolution mirrors the twin: falsy/missing ->
 * "sk-ant-api-x". Result renders Python True/False.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool is_oauth_token(const char *key);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_oauth_token");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *kv = fx ? json_obj_get(fx, "key") : NULL;
        const char *key = (kv && kv->type == JSON_STRING && kv->str_val && kv->str_val[0]) ? kv->str_val : "sk-ant-api-x";
        WCUP_VALSTR(is_oauth_token(key) ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_oauth_token");
    }
    return 0;
}
