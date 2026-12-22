/* gate: agent_error_classifier_py___extract_status_code (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int ec_extract_status_code(const char *exc_json);

static void run_one(const char *arg) {
    WCUP_BEGIN("ec_extract_status_code");
    int r = ec_extract_status_code(arg);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ec_extract_status_code");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
