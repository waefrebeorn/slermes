/* gate: _launchservices_https_handler
 *
 * The stub returned "com.google.chrome" for every dump -- a constant that parrots the happy path, so
 * a machine whose https handler is Brave or Edge was reported as Chrome and the gate could not see it.
 * Fixtures are real `defaults read ... LSHandlers` shapes, including the macOS 26 variant where
 * LSHandlerPreferredVersions carries a VERSION NUMBER instead of "-".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *bcd_launchservices_https_handler(const char *dump);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <dump>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("launchservices_https_handler");
        char *r = bcd_launchservices_https_handler(argv[i]);
        WCUP_VALSTR(r ? r : "<none>");
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("launchservices_https_handler");
    }
    return 0;
}
