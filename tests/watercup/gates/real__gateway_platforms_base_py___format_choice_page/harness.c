/* gate: _format_choice_page */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_choice_page_core(long long total, long long page_in, long long per_page, const char *page_info_fmt, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_format_choice_page");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char cp[512];
        gw_choice_page_core((long long)(json_obj_get(fx, "total") && json_obj_get(fx, "total")->type == JSON_NUMBER ? json_obj_get(fx, "total")->num_val : 0.0), (long long)(json_obj_get(fx, "page") && json_obj_get(fx, "page")->type == JSON_NUMBER ? json_obj_get(fx, "page")->num_val : 0.0), (long long)(json_obj_get(fx, "per_page") && json_obj_get(fx, "per_page")->type == JSON_NUMBER ? json_obj_get(fx, "per_page")->num_val : 0.0), "x", cp, sizeof(cp));
        char pack[512];
        snprintf(pack, sizeof(pack), "%s", cp);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_format_choice_page");
    }
    return 0;
}
