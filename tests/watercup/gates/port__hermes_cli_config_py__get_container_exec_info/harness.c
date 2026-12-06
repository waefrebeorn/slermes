/* gate: port__hermes_cli_config_py__get_container_exec_info
 *
 * Fixtures are .container-mode file contents ("MISSING" = no file,
 * "DEV1\n<content>" = HERMES_DEV=1). Pack: result JSON or "none".
 * The harness writes the file into the cwd home (".") per fixture.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *cfg_get_container_exec_info(const char *hermes_home);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s get_container_exec_info <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("get_container_exec_info");
        const char *fix = argv[i];
        int dev1 = 0;
        const char *content = fix;
        if (strncmp(fix, "DEV1\n", 5) == 0) { dev1 = 1; content = fix + 5; }
        remove(".container-mode");
        if (strcmp(content, "MISSING") != 0) {
            FILE *f = fopen(".container-mode", "wb");
            if (f) {
                /* BOM: prefix expands to a real UTF-8 BOM (U+FEFF cannot
                 * ride argv through CP1252 transport). */
                if (strncmp(content, "BOM:", 4) == 0) {
                    unsigned char bom[3] = {0xEF, 0xBB, 0xBF};
                    fwrite(bom, 1, 3, f);
                    content += 4;
                }
                fwrite(content, 1, strlen(content), f);
                fclose(f);
            }
        }
        if (dev1) setenv("HERMES_DEV", "1", 1);
        else unsetenv("HERMES_DEV");
        char *res = cfg_get_container_exec_info(".");
        WCUP_VALSTR(res ? res : "none");
        free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("get_container_exec_info");
    }
    return 0;
}
