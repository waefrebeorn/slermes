/* gate: _endpoint_speaks_anthropic_messages */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_endpoint_speaks_anthropic_messages_core(const char *base_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_endpoint_speaks_anthropic_messages");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = auxc_endpoint_speaks_anthropic_messages_core((json_obj_get(fx, "u") && json_obj_get(fx, "u")->type == JSON_STRING ? json_obj_get(fx, "u")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_endpoint_speaks_anthropic_messages");
    }
    return 0;
}
