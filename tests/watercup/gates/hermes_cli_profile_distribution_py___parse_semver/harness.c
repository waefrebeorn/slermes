/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *pd_parse_semver_json(const json_t *fx, char *errbuf, size_t errsz, const char **orig_out);
static void run_one(const char *arg) {
    WCUP_BEGIN("pd_parse_semver_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char errbuf[1024];
    errbuf[0] = '\0';
    char *r = pd_parse_semver_json(fx, errbuf, sizeof(errbuf), NULL);
    char out[1600];
    if (r) snprintf(out, sizeof(out), "%s", r);
    else snprintf(out, sizeof(out), "exc:%s", errbuf);
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("pd_parse_semver_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
