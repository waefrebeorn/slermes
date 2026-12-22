/* gate: _getenv
 * Wired harness: calls anthropic_adapter_getenv
 * (src/agent/anthropic_adapter_ports.c) with arg "name<TAB>default".
 * The previous harness echoed the fixture expected field and never
 * called a port. Per-case "env" field setenv/unsetenv's the name
 * before the call, mirroring the twin seam stub (process-env read
 * of _get_secret, restored after each case).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *anthropic_adapter_getenv(const char *arg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_getenv");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *nv = fx ? json_obj_get(fx, "name") : NULL;
        const char *name = (nv && nv->type == JSON_STRING && nv->str_val && nv->str_val[0]) ? nv->str_val : "NOPE_XYZ";
        json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
        const char *def = (dv && dv->type == JSON_STRING && dv->str_val && dv->str_val[0]) ? dv->str_val : "dflt";
        json_t *ev = fx ? json_obj_get(fx, "env") : NULL;
        if (ev && ev->type == JSON_STRING) setenv(name, ev->str_val ? ev->str_val : "", 1);
        else unsetenv(name);
        char arg[1024];
        snprintf(arg, sizeof arg, "%s%c%s", name, 9, def);
        char *res = anthropic_adapter_getenv(arg);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_getenv");
    }
    return 0;
}
