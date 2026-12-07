/* gate: _sanitize_gateway_final_response */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_sanitize_final_response(const char *platform, const char *text, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sanitize_gateway_final_response");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sf[8192];
        gw_sanitize_final_response((json_obj_get(fx, "platform") && json_obj_get(fx, "platform")->type == JSON_STRING ? json_obj_get(fx, "platform")->str_val : NULL), (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL), sf, sizeof(sf));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", sf);
        WCUP_VALSTR(pack);
        fprintf(stderr, "PACK=%s\n", pack);
        fprintf(stderr, "PACK=%s\n", pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sanitize_gateway_final_response");
    }
    return 0;
}
