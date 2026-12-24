/* gate: port__tools_mcp_auth_coordinator_py__redirect_iss_for_issuer
 * C11 port of tools/mcp/auth/coordinator.py:redirect_iss_for_issuer (pure helper).
 * The harness feeds the fixture JSON object to ca_redirect_iss_for_issuer_json and
 * prints the water-cup cup; the twin renders the LIVE Python result the same
 * way, so a match is value parity over each fixture. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *ca_redirect_iss_for_issuer_json(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("ca_redirect_iss_for_issuer_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = fx ? ca_redirect_iss_for_issuer_json(fx) : NULL;
    WCUP_VALSTR(r ? r : "NULL");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ca_redirect_iss_for_issuer_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s ca_redirect_iss_for_issuer_json <fixture json>...\n", argv[0]);
        return 2;
    }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}