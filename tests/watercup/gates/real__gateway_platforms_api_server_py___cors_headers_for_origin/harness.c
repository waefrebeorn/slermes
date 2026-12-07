/* gate: _cors_headers_for_origin */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_cors_core(const char *origin, int origins_nonempty, int has_star, int listed, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_cors_headers_for_origin");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char ch[4096];
        {
            json_t *orgs = json_obj_get(fx, "origins");
            int nonempty = orgs && orgs->type == JSON_ARRAY && orgs->c.count > 0;
            int star = 0, listed = 0;
            const char *origin = (json_obj_get(fx, "origin") && json_obj_get(fx, "origin")->type == JSON_STRING ? json_obj_get(fx, "origin")->str_val : NULL);
            if (orgs && orgs->type == JSON_ARRAY)
                for (size_t i = 0; i < orgs->c.count; i++) {
                    json_t *it = orgs->c.items[i];
                    if (!it || it->type != JSON_STRING) continue;
                    if (strcmp(it->str_val, "*") == 0) star = 1;
                    if (origin && strcmp(it->str_val, origin) == 0) listed = 1;
                }
            gw_apis_cors_core(origin, nonempty, star, listed, ch, sizeof(ch));
        }
        char pack[4096];
        snprintf(pack, sizeof(pack), "%s", ch);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_cors_headers_for_origin");
    }
    return 0;
}
