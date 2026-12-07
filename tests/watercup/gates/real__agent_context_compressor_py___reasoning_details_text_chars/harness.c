/* gate: _reasoning_details_text_chars */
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
        WCUP_BEGIN("_reasoning_details_text_chars");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[128];
        {
            json_t *v = json_obj_get(fx, "value");
            long long total = 0;
            if (v && v->type == JSON_STRING) total = (long long)strlen(v->str_val);
            else if (v && v->type == JSON_OBJECT) {
                static const char *kk[3] = {"thinking", "text", "summary"};
                for (int i = 0; i < 3; i++) {
                    json_t *pv = json_obj_get(v, kk[i]);
                    if (pv && pv->type == JSON_STRING) total += (long long)strlen(pv->str_val);
                }
            } else if (v && v->type == JSON_ARRAY) {
                static const char *kk[3] = {"thinking", "text", "summary"};
                for (size_t i = 0; i < v->c.count; i++) {
                    json_t *part = v->c.items[i];
                    if (!part) continue;
                    if (part->type == JSON_STRING) total += (long long)strlen(part->str_val);
                    else if (part->type == JSON_OBJECT)
                        for (int ki = 0; ki < 3; ki++) {
                            json_t *pv = json_obj_get(part, kk[ki]);
                            if (pv && pv->type == JSON_STRING) total += (long long)strlen(pv->str_val);
                        }
                }
            }
            snprintf(pack, sizeof(pack), "%lld", total);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_reasoning_details_text_chars");
    }
    return 0;
}
