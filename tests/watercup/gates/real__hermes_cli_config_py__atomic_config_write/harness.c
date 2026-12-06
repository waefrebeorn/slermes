/* gate: real__hermes_cli_config_py__atomic_config_write
 *
 * Sandbox file fixtures "EXISTING_JSON|DATA_JSON" (EXISTING "-" = no
 * file). Pack "<token>|<final dump>": token ok|refuse-omitted|refuse-other.
 * _refuse_failed_read / redacted-credential refusal are outside the
 * fixture shapes (documented in gate note).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern int config_py_atomic_config_write(const char *config_path, const json_t *data);
extern json_t *read_user_config_raw(const char *cfg_path);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("atomic_config_write");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *err = NULL;
        json_t *data = NULL;
        remove("cfg.yaml");
        if (bar && strncmp(fix, "-", 1) != 0) {
            char *exist_s = strndup(fix, (size_t)(bar - fix));
            FILE *f = fopen("cfg.yaml", "wb");
            if (f) { fwrite(exist_s, 1, strlen(exist_s), f); fclose(f); }
            free(exist_s);
        }
        if (bar) data = json_parse(bar + 1, &err);
        int rc = config_py_atomic_config_write("cfg.yaml", data);
        const char *token = rc == -2 ? "refuse-omitted" : (rc == 0 ? "ok" : "refuse-other");
        char *final_dump = NULL;
        if (rc == 0) {
            json_t *fin = read_user_config_raw("cfg.yaml");
            final_dump = fin ? json_dumps_default(fin) : NULL;
            if (fin) json_free(fin);
        }
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s|%s", token, final_dump ? final_dump : "");
        WCUP_VALSTR(pack);
        free(final_dump);
        if (data) json_free(data);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("atomic_config_write");
    }
    return 0;
}
