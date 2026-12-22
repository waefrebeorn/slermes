/* gate: provider_label
 * Wired harness: calls provider_label (src/hermes_cli/provider_meta.c).
 * The previous harness echoed the fixture expected field and never
 * called a port. Provider resolution mirrors the twin: falsy/missing
 * provider -> "openai".
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *provider_label(const char *provider);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("provider_label");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "provider") : NULL;
        const char *prov = (pv && pv->type == JSON_STRING && pv->str_val && pv->str_val[0]) ? pv->str_val : "openai";
        char *res = provider_label(prov);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("provider_label");
    }
    return 0;
}
