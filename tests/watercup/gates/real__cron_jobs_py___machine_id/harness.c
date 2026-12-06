/* gate: _machine_id core -- fixtures env values ("" = unset); pid normalized to P when from hostname form */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <windows.h>
#include "watercup.h"
extern char *cronjobs_machine_id_core(const char *env_value, const char *hostname, long long pid);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    char host[512];
    host[0] = '\0';
    { DWORD hnsz = (DWORD)sizeof(host);
      if (!GetComputerNameA(host, &hnsz) || !host[0]) {
          const char *cn = getenv("COMPUTERNAME");
          snprintf(host, sizeof(host), "%s", cn ? cn : "unknown");
      } }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_machine_id");
        const char *envv = argv[i];
        { const char *q = envv; while (*q && isspace((unsigned char)*q)) q++; if (!*q) envv = NULL; }
        char *r = cronjobs_machine_id_core(envv, host, (long long)getpid());
        char pack[1024];
        /* normalize trailing :pid when not the explicit env form */
        char *colon = r ? strrchr(r, ':') : NULL;
        if (r && !envv && colon && colon != r) {
            snprintf(pack, sizeof(pack), "%.*s:P", (int)(colon - r), r);
            for (char *q = pack; *q && *q != ':'; q++) *q = (char)tolower((unsigned char)*q);
        } else {
            snprintf(pack, sizeof(pack), "%s", r ? r : "null");
        }
        WCUP_VALSTR(pack);
        fprintf(stderr, "PACK=%s\n", pack);
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_machine_id");
    }
    return 0;
}
