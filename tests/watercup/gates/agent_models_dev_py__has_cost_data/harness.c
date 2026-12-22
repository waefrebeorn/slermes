/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool models_dev_has_cost_data(json_t *entry);
static void run_one(const char *arg) {
    WCUP_BEGIN("models_dev_has_cost_data");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *entry = fx ? json_obj_get(fx, "entry") : NULL;
    bool r = models_dev_has_cost_data((json_t *)entry);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("models_dev_has_cost_data");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
