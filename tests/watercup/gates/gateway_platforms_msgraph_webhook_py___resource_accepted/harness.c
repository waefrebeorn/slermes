/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool msgraph_resource_accepted(const char *resource, const char *accepted_patterns);
static void run_one(const char *arg) {
    WCUP_BEGIN("msgraph_resource_accepted");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *rv = fx ? json_obj_get(fx, "resource") : NULL;
    const char *resource = (rv && rv->type == JSON_STRING) ? rv->str_val : NULL;
    /* patterns joined by newline (C port's list encoding) */
    char pats[2048];
    pats[0] = '\0';
    const json_t *pv = fx ? json_obj_get(fx, "patterns") : NULL;
    if (pv && pv->type == JSON_ARRAY) {
        for (size_t i = 0; i < pv->c.count; i++) {
            json_t *e = pv->c.items[i];
            if (!e || e->type != JSON_STRING || !e->str_val) continue;
            if (i) strncat(pats, "\n", sizeof(pats) - strlen(pats) - 1);
            strncat(pats, e->str_val, sizeof(pats) - strlen(pats) - 1);
        }
    }
    bool r = msgraph_resource_accepted(resource, pats);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("msgraph_resource_accepted");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
