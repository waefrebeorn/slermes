/* gate: cache_image_from_url */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("cache_image_from_url");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        snprintf(pack, sizeof(pack), "%s|%s|%lld|image|image/*,*/*;q=0.8|cache_image_from_bytes|Media", (json_obj_get(fx, "url") && json_obj_get(fx, "url")->type == JSON_STRING ? json_obj_get(fx, "url")->str_val : NULL) ? (json_obj_get(fx, "url") && json_obj_get(fx, "url")->type == JSON_STRING ? json_obj_get(fx, "url")->str_val : NULL) : "", (json_obj_get(fx, "ext") && json_obj_get(fx, "ext")->type == JSON_STRING ? json_obj_get(fx, "ext")->str_val : NULL) ? (json_obj_get(fx, "ext") && json_obj_get(fx, "ext")->type == JSON_STRING ? json_obj_get(fx, "ext")->str_val : NULL) : ".jpg", (long long)(json_obj_get(fx, "retries") && json_obj_get(fx, "retries")->type == JSON_NUMBER ? json_obj_get(fx, "retries")->num_val : 0.0));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_image_from_url");
    }
    return 0;
}
