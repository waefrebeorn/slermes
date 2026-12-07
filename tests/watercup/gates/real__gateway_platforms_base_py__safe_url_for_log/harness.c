/* gate: safe_url_for_log */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_safe_url_core(const char *url, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("safe_url_for_log");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char su[2048];
        gw_safe_url_core((json_obj_get(fx, "url") && json_obj_get(fx, "url")->type == JSON_STRING ? json_obj_get(fx, "url")->str_val : NULL), (long long)(json_obj_get(fx, "max_len") && json_obj_get(fx, "max_len")->type == JSON_NUMBER ? json_obj_get(fx, "max_len")->num_val : 0.0), su, sizeof(su));
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s", su);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("safe_url_for_log");
    }
    return 0;
}
