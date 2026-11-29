/* gate: real__hermes_cli_active_sessions_py___registry_home -- EXCLUDED, and says so instead of printing a cup.
 *
 * This harness previously called a GAP sentinel returning the function's own name, which the runner compared to
 * live Python and reported as a CUP MISMATCH. A mismatch implies a wrong port; here there is nothing a harness
 * could observe. Declaring the exclusion keeps the gate visible as a decision (impure: Path() from get_hermes_home(), i.e. machine layout) rather than as a failure
 * that invites someone to write a fake body for it.
 */
#include <stdio.h>
int main(void) {
    printf("NON-DISCRIMINATING: impure: Path() from get_hermes_home(), i.e. machine layout\n");
    return 0;
}
