/* gate: real__gateway_run_py___get_cached_session_source -- EXCLUDED, and says so instead of printing a cup.
 *
 * This harness previously called a GAP sentinel returning the function's own name, which the runner compared to
 * live Python and reported as a CUP MISMATCH. A mismatch implies a wrong port; here there is nothing a harness
 * could observe. Declaring the exclusion keeps the gate visible as a decision (impure: method reading self._session_sources) rather than as a failure
 * that invites someone to write a fake body for it.
 */
#include <stdio.h>
int main(void) {
    printf("NON-DISCRIMINATING: impure: method reading self._session_sources\n");
    return 0;
}
