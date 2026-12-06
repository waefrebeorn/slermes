/* gate: _is_anthropic_compat_endpoint */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool auxc_is_anthropic_compat_endpoint(const char *provider, const char *base_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_anthropic_compat_endpoint");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_is_anthropic_compat_endpoint((json_obj_get(fx, "p") && json_obj_get(fx, "p")->type == JSON_STRING ? json_obj_get(fx, "p")->str_val : NULL), (json_obj_get(fx, "u") && json_obj_get(fx, "u")->type == JSON_STRING ? json_obj_get(fx, "u")->str_val : NULL));
        char pack[32];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_anthropic_compat_endpoint");
    }
    return 0;
}
