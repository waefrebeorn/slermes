/* gate: _auto_truncate_response_history */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_truncate_core(const char *ids_csv, const char *summary_mask_csv, long long limit, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_auto_truncate_response_history");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *hist = json_obj_get(fx, "history");
            json_t *flags = json_obj_get(fx, "summary_flags");
            char ids[4096] = "";
            char mask[1024] = "";
            if (hist && hist->type == JSON_ARRAY)
                for (size_t i = 0; i < hist->c.count; i++) {
                    json_t *m = hist->c.items[i];
                    json_t *idv = (m && m->type == JSON_OBJECT) ? json_obj_get(m, "id") : NULL;
                    if (i) { strncat(ids, ",", sizeof(ids) - strlen(ids) - 1); strncat(mask, ",", sizeof(mask) - strlen(mask) - 1); }
                    if (idv && idv->type == JSON_STRING) strncat(ids, idv->str_val, sizeof(ids) - strlen(ids) - 1);
                    else snprintf(ids + strlen(ids), sizeof(ids) - strlen(ids), "%zu", i);
                    int fl = 0;
                    if (flags && flags->type == JSON_ARRAY && i < flags->c.count) {
                        json_t *fv = flags->c.items[i];
                        fl = fv && fv->type == JSON_BOOL && fv->bool_val;
                    }
                    strncat(mask, fl ? "1" : "0", sizeof(mask) - strlen(mask) - 1);
                }
            gw_apis_truncate_core(ids, mask, (long long)(json_obj_get(fx, "limit") && json_obj_get(fx, "limit")->type == JSON_NUMBER ? json_obj_get(fx, "limit")->num_val : 0.0), pack, sizeof(pack));
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_auto_truncate_response_history");
    }
    return 0;
}
