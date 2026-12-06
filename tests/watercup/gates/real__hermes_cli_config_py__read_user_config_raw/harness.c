/* gate: real__hermes_cli_config_py__read_user_config_raw
 * Sandbox cfg.yaml fixtures (content or "MISSING"). Pack dump. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *read_user_config_raw(const char *cfg_path);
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
        WCUP_BEGIN("read_user_config_raw");
        remove("cfg.yaml");
        if (strcmp(argv[i], "MISSING") != 0) wf(argv[i]);
        json_t *res = read_user_config_raw("cfg.yaml");
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("read_user_config_raw");
    }
    return 0;
}
