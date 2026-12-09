/* gate: port__tools_website_policy_py___normalize_host — traced copy of cli_tools_website_policy__normalize_host (void) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"


extern void cli_tools_website_policy__normalize_host(const char *host, char *buf, size_t bufsize);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cli_tools_website_policy__normalize_host <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_host");
        char buf[512];
        const char *host = strcmp(argv[i], "NULL") == 0 ? NULL : argv[i];
        cli_tools_website_policy__normalize_host(host, buf, sizeof(buf));
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_host");
    }
    return 0;
}
