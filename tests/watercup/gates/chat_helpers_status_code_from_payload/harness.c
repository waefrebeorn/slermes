/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern int cch_status_code_from_payload(const json_t *payload);
static void run_one(const char *arg) {
    WCUP_BEGIN("cch_status_code_from_payload");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *payload = fx ? json_obj_get(fx, "payload") : NULL;
    int r = cch_status_code_from_payload(payload);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", r >= 0 ? r : 0);
    /* twin renders None as "0" to share the -1 sentinel */
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cch_status_code_from_payload");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
