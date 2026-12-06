/* gate: build_nvidia_nim_headers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern char *auxc_build_nvidia_nim_headers_core(const char *base_url);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("build_nvidia_nim_headers");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *rr = auxc_build_nvidia_nim_headers_core((json_obj_get(fx, "u") && json_obj_get(fx, "u")->type == JSON_STRING ? json_obj_get(fx, "u")->str_val : NULL));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "null");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("build_nvidia_nim_headers");
    }
    return 0;
}
