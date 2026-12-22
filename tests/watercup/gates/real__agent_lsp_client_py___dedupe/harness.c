/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern json_t *w23_client_785ca6_dedupe(const json_t *lists);
static void run_one(const char *arg) {
    WCUP_BEGIN("w23_dedupe");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *lists = fx ? json_obj_get(fx, "lists") : NULL;
    json_t *r = w23_client_785ca6_dedupe(lists);
    char out[4096];
    size_t pos = 0;
    out[0] = '\0';
    if (r && r->type == JSON_ARRAY) {
        for (size_t i = 0; i < r->c.count; i++) {
            const json_t *mv = json_obj_get(r->c.items[i], "message");
            const char *m = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
            pos += snprintf(out + pos, sizeof(out) - pos, "%s%s", i ? ";" : "", m);
        }
    }
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("w23_dedupe");
    json_free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
