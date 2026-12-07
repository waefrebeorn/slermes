/* gate: _redact_gateway_user_facing_secrets */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_redact_secrets(const char *text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_gateway_user_facing_secrets");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char rs[8192];
        gw_redact_secrets((json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), rs, sizeof(rs));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", rs);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_redact_gateway_user_facing_secrets");
    }
    return 0;
}
