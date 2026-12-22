/* gate: port__hermes_cli_env_loader_py___env_keys_defined_in_dotenv
 * Wired harness (was a traced copy of the print-echo stub):
 * materializes the fixture's env_hex as a temp file and calls
 * the value port hermes_cli_env_loader_env_keys, mirroring
 * the twin. Fixture {"env_hex": "..."} or {"absent": true}.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *hermes_cli_env_loader_env_keys(const char *path);

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("env_keys_defined_in_dotenv");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char path[1100];
    snprintf(path, sizeof(path), "%swc_envkeys_%d.env", td, (int)getpid());
    unlink(path);
    const json_t *hx = fx ? json_obj_get(fx, "env_hex") : NULL;
    if (hx && hx->type == JSON_STRING && hx->str_val) {
        FILE *f = fopen(path, "wb");
        if (f) {
            for (const char *p = hx->str_val; p[0] && p[1]; p += 2) {
                unsigned char b = (unsigned char)((hexval(p[0]) << 4) | hexval(p[1]));
                fputc(b, f);
            }
            fclose(f);
        }
    }
    char *result = hermes_cli_env_loader_env_keys(path);
    WCUP_VALSTR(result ? result : "");
    free(result);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("env_keys_defined_in_dotenv");
    unlink(path);
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_cli_env_loader_env_keys <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
