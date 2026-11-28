/* gate: _normalize_run_budget_seconds(value) -> float | None.
 * The port returns presence and writes the value out, so the cup can differ between inputs. */
#include <stdio.h>
#include <string.h>
#include "watercup.h"
int agent_agent_init_u_normalize_run_budget_seconds(const char *arg, double *out);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        double v = 0.0;
        WCUP_BEGIN("gate");
        int has = agent_agent_init_u_normalize_run_budget_seconds(argv[i], &v);
        char rendered[64];
        if (has) snprintf(rendered, sizeof rendered, "%.17g", v);
        else snprintf(rendered, sizeof rendered, "null");
        WCUP_VALSTR(rendered);
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
    }
    return 0;
}
