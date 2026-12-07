/* gate: _hygiene_compression_timeout_message */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_hygiene_timeout_core(int total_exhausted, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_hygiene_compression_timeout_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ht[1024];
        gw_hygiene_timeout_core((json_obj_get(fx, "total") && json_obj_get(fx, "total")->type == JSON_BOOL && json_obj_get(fx, "total")->bool_val ? 1 : 0), ht, sizeof(ht));
        char pack[1024];
        snprintf(pack, sizeof(pack), "%s", ht);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_hygiene_compression_timeout_message");
    }
    return 0;
}
