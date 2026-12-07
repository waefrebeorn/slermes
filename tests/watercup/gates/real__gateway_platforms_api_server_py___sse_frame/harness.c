/* gate: _sse_frame */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_sse_core(const char *json_str, const char *event, int has_id, long long id_val, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_sse_frame");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *data = json_obj_get(fx, "data");
            char *rendered = data ? json_dumps_default(data) : NULL;
            char framed[4096];
            gw_apis_sse_core(rendered ? rendered : "null", (json_obj_get(fx, "event") && json_obj_get(fx, "event")->type == JSON_STRING ? json_obj_get(fx, "event")->str_val : NULL), (json_obj_get(fx, "id") && json_obj_get(fx, "id")->type == JSON_NUMBER) ? 1 : 0, (long long)(json_obj_get(fx, "id") && json_obj_get(fx, "id")->type == JSON_NUMBER ? json_obj_get(fx, "id")->num_val : 0.0), framed, sizeof(framed));
            snprintf(pack, sizeof(pack), "%s", framed);
            free(rendered);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_sse_frame");
    }
    return 0;
}
