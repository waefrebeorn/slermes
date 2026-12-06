/* gate: real__hermes_cli_config_py__require_readable_config_before_write
 * Sandbox file fixtures; pack the rc token (0 empty-ok, 1 dict, -3 parse,
 * -4 nondict). "X" in content = literal \\n newline. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
extern int config_py_require_readable_config_before_write(const char *config_path);
static void wf(const char *content) {
    FILE *f = fopen("cfg.yaml", "wb");
    if (!f) return;
    for (const char *p = content; *p; p++) {
        if (p[0] == '\\' && p[1] == 'n') { fputc('\n', f); p++; }
        else fputc(*p, f);
    }
    fclose(f);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("require_readable_config_before_write");
        const char *mode = argv[i];
        remove("cfg.yaml");
        if (strcmp(mode, "missing") != 0) wf(mode);
        int rc = config_py_require_readable_config_before_write("cfg.yaml");
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", rc);
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("require_readable_config_before_write");
    }
    return 0;
}
