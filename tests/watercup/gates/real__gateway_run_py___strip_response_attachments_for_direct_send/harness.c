/* gate: _strip_response_attachments_for_direct_send */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_strip_attachments_core(const char *cleaned, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_response_attachments_for_direct_send");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char sa[8192];
        gw_strip_attachments_core((json_obj_get(fx, "response") && json_obj_get(fx, "response")->type == JSON_STRING ? json_obj_get(fx, "response")->str_val : NULL), sa, sizeof(sa));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", sa);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_response_attachments_for_direct_send");
    }
    return 0;
}
