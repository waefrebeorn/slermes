/* gate: hermes_cli_dump_py___count_skills — traced copy of hermes_cli_dump_u_count_skills */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "watercup.h"

extern int hermes_cli_dump_u_count_skills(const char *input);

static void trace_one(const char *input) {
    WCUP_BEGIN("hermes_cli_dump_u_count_skills");
    fflush(stdout);
        FILE *tmp = tmpfile();
        int saved = dup(fileno(stdout));
        dup2(fileno(tmp), fileno(stdout));
        int result = hermes_cli_dump_u_count_skills(input);
        fflush(stdout);
        dup2(saved, fileno(stdout));
        close(saved);
        char buf[4096];
        buf[0] = '\0';
        if (tmp) { rewind(tmp); size_t n = fread(buf, 1, sizeof buf - 1, tmp); buf[n] = '\0'; fclose(tmp); }
    size_t l = strlen(buf);
    while (l && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) buf[--l] = '\0';
    if (buf[0]) WCUP_VALSTR(buf);
    else { char num[32]; snprintf(num, sizeof num, "%d", result); WCUP_VALSTR(num); }
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("hermes_cli_dump_u_count_skills");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_dump_u_count_skills <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
