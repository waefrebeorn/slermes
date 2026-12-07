/* gate: _profile_cache_roots */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_profile_roots_core(const json_t *profile_dirs, const char *home, const char *connector_subdir, const char *const *subdirs, int nsubdirs, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_profile_cache_roots");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        static const char *const subs[] = {"images", "audio", "videos", "documents", "screenshots", "generated"};
        char pr[8192];
        gw_profile_roots_core(json_obj_get(fx, "profiles"), (json_obj_get(fx, "home") && json_obj_get(fx, "home")->type == JSON_STRING ? json_obj_get(fx, "home")->str_val : NULL), "downloads/connectors", subs, 6, pr, sizeof(pr));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", pr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_profile_cache_roots");
    }
    return 0;
}
