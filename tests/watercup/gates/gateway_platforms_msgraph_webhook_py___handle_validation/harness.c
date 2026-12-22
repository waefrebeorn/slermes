/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *msgraph_handle_validation_decide(bool source_allowed, const char *validation_token);
static void run_one(const char *arg) {
    WCUP_BEGIN("msgraph_handle_validation_decide");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *av = fx ? json_obj_get(fx, "allowed") : NULL;
    bool allowed = !av || av->type != JSON_BOOL || av->bool_val;
    const json_t *tv = fx ? json_obj_get(fx, "token") : NULL;
    const char *token = (tv && tv->type == JSON_STRING) ? tv->str_val : NULL;
    char *r = msgraph_handle_validation_decide(allowed, token);
    WCUP_VALSTR(r ? r : "");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("msgraph_handle_validation_decide");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
