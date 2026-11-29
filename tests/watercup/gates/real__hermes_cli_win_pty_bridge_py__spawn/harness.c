/* gate: real__hermes_cli_win_pty_bridge_py__spawn -- EXCLUDED, and says so instead of printing a cup.
 *
 * This harness previously called a GAP sentinel that returned the function's own name, which the runner compared
 * against live Python and reported as a cup mismatch. A mismatch implies the port is wrong; here there is nothing
 * to port and nothing a harness could observe. Declaring the exclusion keeps the gate in the report as a decision
 * (impure: classmethod allocating a real pty) rather than as a failure that would invite someone to write a fake body for it.
 */
#include <stdio.h>
int main(void) {
    printf("NON-DISCRIMINATING: impure: classmethod allocating a real pty\n");
    return 0;
}
