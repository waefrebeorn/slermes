/* gate: port__tools_mcp_auth_coordinator_py__settle_configured_client_evidence
 * C11 port of tools/mcp/auth/coordinator.py:settle_configured_client_evidence
 * (pure helper over the storage's recorded evidence). The harness feeds the
 * fixture JSON object to ca_settle_configured_client_evidence_json and prints
 * the water-cup cup; the twin builds a real HermesTokenStorage and renders the
 * LIVE Python result the same way, so a match is value parity per fixture. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *ca_settle_configured_client_evidence_json(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("ca_settle_configured_client_evidence_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    char *r = fx ? ca_settle_configured_client_evidence_json(fx) : NULL;
    WCUP_VALSTR(r ? r : "NULL");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("ca_settle_configured_client_evidence_json");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: %s ca_settle_configured_client_evidence_json <fixture json>...\n", argv[0]);
        return 2;
    }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}