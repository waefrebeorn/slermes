/* gate: port__agent_credential_pool_py___exhausted_ttl -- traced copy of
 * cp_exhausted_ttl (the faithful 3-argument port of agent/credential_pool.py
 * _exhausted_ttl).
 *
 * Input encoding: "<error_code>|<sole_credential 0/1>|<failure_reason or empty>"
 *   e.g. "401|0|"  "429|1|"  "403|0|billing"  "402|0|"  "500|1|"
 * The twin splits the SAME string and calls the live function with the
 * sole_credential and failure_reason keywords; both are KEYWORD-ONLY in the
 * reference, so a positional argument walk could never reach those branches.
 * (which is why the old
 * fixture -- plain 0/1/42/1024/-7 -- was blind: every code but 401/402/429 hits
 * the same default branch).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern long cp_exhausted_ttl(long error_code, bool sole_credential, const char *failure_reason);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cp_exhausted_ttl <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char in[128];
        snprintf(in, sizeof in, "%s", argv[i]);
        long code = 0;
        int sole = 0;
        const char *reason = "";
        char *p1 = strchr(in, '|');
        if (p1) {
            *p1 = 0;
            char *p2 = strchr(p1 + 1, '|');
            sole = atoi(p1 + 1);
            reason = p2 ? p2 + 1 : "";
        }
        code = strtol(in, NULL, 10);
        WCUP_BEGIN("cp_exhausted_ttl");
        fflush(stdout);
        int _sv = dup(1);
        FILE *_dn = fopen("/dev/null", "w");
        if (_dn) dup2(fileno(_dn), 1);
        long result = cp_exhausted_ttl(code, sole != 0, reason);
        fflush(stdout);
        if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
        char buf[32];
        snprintf(buf, sizeof(buf), "%ld", (long)result);
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cp_exhausted_ttl");
    }
    return 0;
}
