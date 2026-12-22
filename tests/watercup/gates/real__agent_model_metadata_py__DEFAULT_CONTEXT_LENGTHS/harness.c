/* gate: real__agent_model_metadata_py__DEFAULT_CONTEXT_LENGTHS  (DATA parity, not a function)
 *
 * Prints every catalogue key=value the C side carries, sorted. The twin prints the same from the
 * live module dict. A catalogue snapshot is the kind of thing that drifts silently: the C table
 * here had been missing claude-haiku-5, gpt-5.6 and grok-4.7 -- all three PRE-CATALOG STALE keys,
 * i.e. exactly the models whose leftover windows must be refused -- and carried older values for
 * glm-5.3, glm-5.3-flash and grok-4.20. No behavioural fixture caught it, because a stale table
 * still answers consistently; only a data comparison does.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern const char *gaps_dcl_dump(void);   /* "key=value;key=value;..." sorted, malloc'd */

int main(int argc, char **argv) {
    (void)argv;
    if (argc < 2) { fputs("usage: harness", stderr); putchar(10); return 2; }
    WCUP_BEGIN("DEFAULT_CONTEXT_LENGTHS");
    char *dump = gaps_dcl_dump();
    if (getenv("WC_RAW")) fprintf(stderr, "DUMP %s\n", dump ? dump : "EMPTY");
    WCUP_VALSTR(dump ? dump : "EMPTY");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s", cup);
    putchar(10);
    free(dump);
    WCUP_END("DEFAULT_CONTEXT_LENGTHS");
    return 0;
}
