/* gate: port__tools_browser_supervisor_py___install_dialog_bridge — traced copy of browser_supervisor_install_dialog_bridge (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void browser_supervisor_install_dialog_bridge(const char *session_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s browser_supervisor_install_dialog_bridge <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("browser_supervisor_install_dialog_bridge");
    /* Fixture is a JSON string session id; pass its content
     * (strip quotes crudely -- ids in fixtures are plain). */
    const char *sid = argv[i];
    char sidbuf[256];
    size_t sl = strlen(sid);
    if (sl >= 2 && sid[0] == '"' && sid[sl - 1] == '"') {
        snprintf(sidbuf, sizeof(sidbuf), "%.*s", (int)(sl - 2), sid + 1);
        sid = sidbuf;
    }
    browser_supervisor_install_dialog_bridge(sid);
    WCUP_VALSTR("returned");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("browser_supervisor_install_dialog_bridge");
    }
    return 0;
}
