/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include <windows.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool obd_is_seen_json(const json_t *config, const char *flag);
static void run_one(const char *arg) {
    WCUP_BEGIN("obd_is_seen_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    const json_t *fv = fx ? json_obj_get(fx, "flag") : NULL;
    const char *flag = (fv && fv->type == JSON_STRING) ? fv->str_val : NULL;
    bool r = obd_is_seen_json(cfg, flag);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("obd_is_seen_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
