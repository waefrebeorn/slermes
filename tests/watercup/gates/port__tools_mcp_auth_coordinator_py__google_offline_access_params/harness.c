/* gate: port__tools_mcp_auth_coordinator_py__google_offline_access_params
 * C11 port of tools/mcp/auth/coordinator.py:google_offline_access_params (pure helper).
 * The harness feeds the fixture JSON object to ca_google_offline_access_params_json and
 * prints the water-cup cup; the twin renders the LIVE Python dict the same
 * way (canonical compact JSON), so a match is value parity over each fixture. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *ca_google_offline_access_params_json(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("ca_google_offline_access_params_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = fx ? ca_google_offline_access_params_json(fx) : NULL;
    WCUP_VALSTR(r ? r : "NULL");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ca_google_offline_access_params_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s ca_google_offline_access_params_json <fixture json>...\n", argv[0]);
        return 2;
    }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}