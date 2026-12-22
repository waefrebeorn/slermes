/* gate: label_from_token
 * Wired harness: calls label_from_token (credential_pool_custom.c).
 * The previous harness echoed the fixture expected field.
 * Token/fallback resolution mirrors the twin: falsy token -> "",
 * falsy fallback -> "fb".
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
extern const char *label_from_token(const char *token, const char *fallback);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("label_from_token");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "token") : NULL;
        const char *token = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
        json_t *fv = fx ? json_obj_get(fx, "fallback") : NULL;
        const char *fb = (fv && fv->type == JSON_STRING && fv->str_val && fv->str_val[0]) ? fv->str_val : "fb";
        const char *res = label_from_token(token, fb);
        WCUP_VALSTR(res ? res : "");
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("label_from_token");
    }
    return 0;
}
