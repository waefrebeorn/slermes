/* gate: port__hermes_cli_mcp_config_py___oauth_tokens_present */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"

extern int hermes_cli_mcp_config_u_oauth_tokens_present(const char *name);

/* The live fn stats <hermes_home>/mcp-tokens/<safe_filename(name)>.json. The
 * fixture is "a token file exists for this name", so the harness creates it for
 * names starting with "present" -- the twin does exactly the same in its call()
 * override, against the same sandbox home the runner exports to both sides. */
static void mk_token(const char *name) {
    if (strncmp(name, "present", 7) != 0) return;
    const char *home = getenv("SLERMES_HOME");
    if (!home || !*home) home = getenv("HERMES_HOME");
    if (!home || !*home) return;
    char dir[1024], path[1200];
    snprintf(dir, sizeof dir, "%s/mcp-tokens", home);
    mkdir(dir, 0700);
    char safe[160]; size_t j = 0;
    for (const char *q = name; *q && j < sizeof(safe) - 1; q++) {
        unsigned char ch = (unsigned char)*q;
        safe[j++] = ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                     (ch >= '0' && ch <= '9') || ch == '_' || ch == '-') ? (char)ch : '_';
    }
    safe[j] = '\0';
    size_t a = 0, b = j;
    while (a < b && safe[a] == '_') a++;
    while (b > a && safe[b-1] == '_') b--;
    safe[b] = '\0';
    const char *fn = (b > a) ? safe + a : "default";
    snprintf(path, sizeof path, "%s/%s.json", dir, fn);
    FILE *f = fopen(path, "w");
    if (f) { fputs("{}", f); fclose(f); }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <name>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_mcp_config_u_oauth_tokens_present");
        mk_token(argv[i]);
        int result = hermes_cli_mcp_config_u_oauth_tokens_present(argv[i]);
        WCUP_VALINT(result);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_mcp_config_u_oauth_tokens_present");
    }
    return 0;
}
