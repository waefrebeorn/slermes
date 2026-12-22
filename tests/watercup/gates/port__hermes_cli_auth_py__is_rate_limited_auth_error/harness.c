/* gate: is_rate_limited_auth_error
 * Wired harness: calls auth_is_rate_limited_error
 * (src/hermes_cli/auth_helpers.c) over an auth_error_t built from
 * the fixture {kind, code, relogin_required}; kind "generic" passes
 * NULL (the isinstance(AuthError) check fails on the Python side).
 * The previous harness echoed the fixture expected field.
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
#include "auth_helpers.h"
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("is_rate_limited_auth_error");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *kv = fx ? json_obj_get(fx, "kind") : NULL;
        const char *kind = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "auth";
        bool hit = false;
        if (strcmp(kind, "generic") != 0) {
            json_t *cv = fx ? json_obj_get(fx, "code") : NULL;
            const char *code = (cv && cv->type == JSON_STRING) ? cv->str_val : NULL;
            json_t *rv = fx ? json_obj_get(fx, "relogin_required") : NULL;
            bool relogin = (rv && rv->type == JSON_BOOL && rv->bool_val);
            auth_error_t *e = auth_error_new("x", "", code, relogin);
            hit = auth_is_rate_limited_error(e);
            auth_error_free(e);
        }
        WCUP_VALSTR(hit ? "True" : "False");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("is_rate_limited_auth_error");
    }
    return 0;
}
