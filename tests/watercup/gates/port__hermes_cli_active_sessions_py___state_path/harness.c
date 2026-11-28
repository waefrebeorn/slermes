/* gate: _state_path(registry_home) -> Path("active_sessions.json").
 *
 * Separator policy: the C joins with forward slashes throughout, so the twin renders with as_posix()
 * and fixtures carry forward-slash homes. That measures the JOIN and the runtime/ directory, which is
 * what the port decides, instead of os.sep. A str(Path) rendering with backslashes would additionally
 * require the C to rewrite the caller's own separators -- a separate decision, documented as a gap.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
char *acs_state_path_at(const char *registry_home);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("gate");
        char *r = acs_state_path_at(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32]; WCUP_FINALIZE(cup, sizeof cup); printf("%s\n", cup);
        WCUP_END("gate");
        if (r) free(r);
    }
    return 0;
}
