/* gate: _provider_requires_stream */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern int auxc_provider_requires_stream_core(const char *base_url, const json_t *markers, const char *managed_netloc);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_provider_requires_stream");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "markers") : NULL;
        int r = auxc_provider_requires_stream_core((json_obj_get(fx, "u") && json_obj_get(fx, "u")->type == JSON_STRING ? json_obj_get(fx, "u")->str_val : NULL), mv, (json_obj_get(fx, "managed") && json_obj_get(fx, "managed")->type == JSON_STRING ? json_obj_get(fx, "managed")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_provider_requires_stream");
    }
    return 0;
}
