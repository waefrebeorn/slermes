/* gate: real__agent_terminal_env_registry_py__restore_registration -- EXCLUDED, and says so instead of printing a cup.
 *
 * This harness previously called a GAP sentinel that returned the function's own name, which the runner compared
 * against live Python and reported as a cup mismatch. A mismatch implies the port is wrong; here there is nothing
 * to port and nothing a harness could observe. Declaring the exclusion keeps the gate in the report as a decision
 * (phantom: no such function in the declared module or anywhere in the tree) rather than as a failure that would invite someone to write a fake body for it.
 */
#include <stdio.h>
int main(void) {
    printf("NON-DISCRIMINATING: phantom: no such function in the declared module or anywhere in the tree\n");
    return 0;
}
