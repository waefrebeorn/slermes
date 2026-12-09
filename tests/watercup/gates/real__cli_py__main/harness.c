/* gate: main */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include <unistd.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
extern int cli_main(int argc, char **argv);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("main");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        /* Wired: call the real cli_main (src/cli/cli.c) with the
         * fixture argv, stdout+stderr suppressed, and render
         * "exit:<rc>" exactly like the twin renders SystemExit.
         * The old harness echoed the fixture's "expected". */
        char *cargv[20];
        int cargc = 0;
        const json_t *arr = fx ? json_obj_get(fx, "argv") : NULL;
        if (arr && arr->type == JSON_ARRAY) {
            for (size_t k = 0; k < arr->c.count && cargc < 19; k++) {
                const json_t *e = arr->c.items[k];
                cargv[cargc++] = (e && e->type == JSON_STRING && e->str_val) ? e->str_val : "";
            }
        }
        if (cargc == 0) { cargv[0] = "hermes"; cargv[1] = "--help"; cargc = 2; }
        fflush(stdout); fflush(stderr);
        int sv_out = dup(1), sv_err = dup(2);
        FILE *dn = fopen("/dev/null", "w");
        if (dn) { dup2(fileno(dn), 1); dup2(fileno(dn), 2); }
        int rc = cli_main(cargc, cargv);
        fflush(stdout); fflush(stderr);
        if (dn) { dup2(sv_out, 1); dup2(sv_err, 2); fclose(dn); }
        if (sv_out >= 0) close(sv_out);
        if (sv_err >= 0) close(sv_err);
        char pack[512];
        snprintf(pack, sizeof(pack), "exit:%d", rc);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("main");
    }
    return 0;
}
