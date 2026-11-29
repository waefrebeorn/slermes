/* gate: real__agent_conversation_compression_py___compression_lock_holder -- EXCLUDED, and says so instead of printing a cup.
 *
 * This harness previously called a GAP sentinel returning the function's own name, which the runner compared to
 * live Python and reported as a CUP MISMATCH. A mismatch implies a wrong port; here there is nothing a harness
 * could observe. Declaring the exclusion keeps the gate visible as a decision (impure: takes a live agent and builds pid/pidns/tid/instance/uuid) rather than as a failure
 * that invites someone to write a fake body for it.
 */
#include <stdio.h>
int main(void) {
    printf("NON-DISCRIMINATING: impure: takes a live agent and builds pid/pidns/tid/instance/uuid\n");
    return 0;
}
