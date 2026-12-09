/* gate: port__tools_credential_files_py__to_agent_visible_cache_path
 * Wired harness: calls the real port with fixed container_base.
 * The old harness was a traced copy of the WRONG function
 * (clear_credential_files, void). Measured arm: local backend
 * + path under no mount -> host path unchanged.
 * The docker/modal/home-relative backend arms are unmeasured.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern char *cli_tools_credential_files_to_agent_visible_cache_path(const char *host_path, const char *container_base, char *buf, size_t bufsz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cli_tools_credential_files_to_agent_visible_cache_path <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("to_agent_visible_cache_path");
        char buf[1024];
        const char *host = strcmp(argv[i], "NULL") == 0 ? NULL : argv[i];
        char *result = cli_tools_credential_files_to_agent_visible_cache_path(host, "/root/.hermes", buf, sizeof(buf));
        WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("to_agent_visible_cache_path");
    }
    return 0;
}
