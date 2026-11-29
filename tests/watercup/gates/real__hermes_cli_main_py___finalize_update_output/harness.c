/* gate: real__hermes_cli_main_py___finalize_update_output -- EXCLUDED, and says so instead of printing a cup.
 *
 * This harness previously called a GAP sentinel returning the function's own name, which the runner compared to
 * live Python and reported as a CUP MISMATCH. A mismatch implies a wrong port; here there is nothing a harness
 * could observe. Declaring the exclusion keeps the gate visible as a decision (impure: restores sys.stdio, closes a file; also wrong module named) rather than as a failure
 * that invites someone to write a fake body for it.
 */
#include <stdio.h>
int main(void) {
    printf("NON-DISCRIMINATING: impure: restores sys.stdio, closes a file; also wrong module named\n");
    return 0;
}
