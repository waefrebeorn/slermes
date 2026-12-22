/* gate: normalize_provider
 * Wired harness: calls normalize_provider (src/hermes_cli/provider_meta.c).
 * The previous harness echoed the fixture expected field and never
 * called a port. Provider resolution mirrors the twin: absent key ->
 * " GLM ", JSON null -> NULL, string -> as-is.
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
extern const char *normalize_provider(const char *provider);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("normalize_provider");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "provider") : NULL;
        const char *prov;
        if (!fx || !pv) prov = " GLM ";
        else if (pv->type == JSON_STRING) prov = pv->str_val ? pv->str_val : "";
        else prov = NULL;
        const char *res = normalize_provider(prov);
        WCUP_VALSTR(res ? res : "");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("normalize_provider");
    }
    return 0;
}
