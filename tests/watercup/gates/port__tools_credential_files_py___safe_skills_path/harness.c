/* gate: port__tools_credential_files_py___safe_skills_path
 * Wired harness: calls the real port
 * cli_tools_credential_files__safe_skills_path(dir, buf, sz).
 * The old harness was a traced copy of the WRONG function
 * (clear_credential_files, void) rendering a constant.
 * Measured arm: symlink-free dir -> returns dir unchanged
 * (Python str(skills_dir); C port copies skills_dir).
 * The symlink arm (sanitized temp copy at a random mkdtemp
 * path) is unmeasured -- output is non-deterministic and
 * the C port does not scan for symlinks.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"

extern char *cli_tools_credential_files__safe_skills_path(const char *skills_dir, char *buf, size_t bufsz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cli_tools_credential_files__safe_skills_path <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_safe_skills_path");
        char buf[1024];
        char *result = cli_tools_credential_files__safe_skills_path(argv[i], buf, sizeof(buf));
        WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_safe_skills_path");
    }
    return 0;
}
