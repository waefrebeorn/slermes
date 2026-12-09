/* gate: port__tools_credential_files_py__map_cache_path_to_container
 * Wired harness: calls the real port with fixed container_base.
 * The old harness was a traced copy of the WRONG function
 * (clear_credential_files, void). Measured arm: host path
 * under no mounted cache dir -> NULL (Python None).
 * The mounts arm needs real cache dirs under HOME.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include <sys/stat.h>
#include "watercup.h"


extern char *cli_tools_credential_files_map_cache_path_to_container(const char *host_path, const char *container_base, char *buf, size_t bufsz);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cli_tools_credential_files_clear_credential_files <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("map_cache_path_to_container");
        char buf[1024];
        /* Mirror the twin: temp HERMES_HOME with cache/images,
         * kind fixtures mounted/unmounted/empty. */
        char tpath[1024];
        const char *td = getenv("TMPDIR");
        if (!td || !td[0]) {
            DWORD tl = GetTempPathA(sizeof(tpath), tpath);
            td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
            if (tl >= sizeof(tpath)) td = ".";
        }
        char base[1100];
        snprintf(base, sizeof(base), "%swc_cred_home", td);
        if (base[strlen(base) - 1] == '/' || base[strlen(base) - 1] == 92) base[strlen(base) - 1] = 0;
        {
            char p1[1200], p2[1300];
            snprintf(p1, sizeof(p1), "%s/cache", base);
            snprintf(p2, sizeof(p2), "%s/cache/images", base);
            mkdir(p1); mkdir(p2);
        }
        setenv("HERMES_HOME", base, 1);
        char hostbuf[1400];
        const char *host;
        if (strcmp(argv[i], "mounted") == 0) {
            snprintf(hostbuf, sizeof(hostbuf), "%s/cache/images/pic.png", base);
            host = hostbuf;
        } else if (strcmp(argv[i], "unmounted") == 0) {
            host = "/elsewhere/x.png";
        } else if (strcmp(argv[i], "NULL") == 0) {
            host = NULL;
        } else {
            host = argv[i];
        }
        char *result = cli_tools_credential_files_map_cache_path_to_container(host, "/root/.hermes", buf, sizeof(buf));
        WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("map_cache_path_to_container");
    }
    return 0;
}
