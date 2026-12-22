/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *szf_format_bytes(const char *input);
static void run_one(const char *arg) {
    WCUP_BEGIN("szf_format_bytes");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *nv = fx ? json_obj_get(fx, "n") : NULL;
    char nbuf[128];
    const char *input = NULL;
    if (nv && nv->type == JSON_STRING) input = nv->str_val;
    else if (nv && nv->type == JSON_NUMBER) {
        if (nv->num_val == (double)(long long)nv->num_val)
            snprintf(nbuf, sizeof(nbuf), "%lld", (long long)nv->num_val);
        else
            snprintf(nbuf, sizeof(nbuf), "%.15g", nv->num_val);
        input = nbuf;
    } else if (nv && nv->type == JSON_BOOL) {
        input = nv->bool_val ? "True" : "False";
    }
    char *r = szf_format_bytes(input);
    WCUP_VALSTR(r ? r : "?");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("szf_format_bytes");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
