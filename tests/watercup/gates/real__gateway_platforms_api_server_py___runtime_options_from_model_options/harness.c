/* gate: _runtime_options_from_model_options */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_runtime_core(const char *value, int is_null, int has_nul, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_runtime_options_from_model_options");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *mo = json_obj_get(fx, "model_options");
            char enabled_s[64] = "none";
            char effort_s[256] = "none";
            char tier_s[256] = "none";
            if (mo && mo->type == JSON_OBJECT) {
                json_t *rs = json_obj_get(mo, "reasoning");
                if (rs && rs->type == JSON_OBJECT) {
                    json_t *en = json_obj_get(rs, "enabled");
                    json_t *ef = json_obj_get(rs, "effort");
                    char cleaned[256];
                    gw_apis_clean_runtime_core(ef && ef->type == JSON_STRING ? ef->str_val : NULL,
                        !(ef && ef->type == JSON_STRING), 0, 32, cleaned, sizeof(cleaned));
                    if (en && en->type == JSON_BOOL && !en->bool_val)
                        snprintf(enabled_s, sizeof(enabled_s), "False");
                    else if (*cleaned) {
                        snprintf(enabled_s, sizeof(enabled_s), "True");
                        snprintf(effort_s, sizeof(effort_s), "%s", cleaned);
                    } else if (en && en->type == JSON_BOOL && en->bool_val)
                        snprintf(enabled_s, sizeof(enabled_s), "True");
                    else if (en && en->type == JSON_BOOL)
                        snprintf(enabled_s, sizeof(enabled_s), "False");
                }
                json_t *st = json_obj_get(mo, "service_tier");
                char cleaned2[256];
                gw_apis_clean_runtime_core(st && st->type == JSON_STRING ? st->str_val : NULL,
                    !(st && st->type == JSON_STRING), 0, 32, cleaned2, sizeof(cleaned2));
                if (*cleaned2) {
                    snprintf(tier_s, sizeof(tier_s), "%s", cleaned2);
                } else {
                    json_t *fv = json_obj_get(mo, "fast");
                    int fast_on = 0;
                    if (fv && fv->type == JSON_BOOL) fast_on = fv->bool_val ? 1 : 0;
                    else if (fv && fv->type == JSON_STRING) {
                        const char *sv = fv->str_val;
                        while (*sv == ' ' || *sv == '\t') sv++;
                        char low[64];
                        size_t li = 0;
                        for (; sv[li] && li < sizeof(low) - 1; li++) low[li] = tolower((unsigned char)sv[li]);
                        low[li] = '\0';
                        while (li > 0 && isspace((unsigned char)low[li - 1])) low[--li] = '\0';
                        fast_on = (!strcmp(low, "1") || !strcmp(low, "true") || !strcmp(low, "yes") || !strcmp(low, "on")) ? 1 : 0;
                    } else if (fv && fv->type == JSON_NUMBER) fast_on = fv->num_val != 0.0 ? 1 : 0;
                    if (fast_on) snprintf(tier_s, sizeof(tier_s), "priority");
                }
            }
            snprintf(pack, sizeof(pack), "%s|%s|%s", enabled_s, effort_s, tier_s);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_runtime_options_from_model_options");
    }
    return 0;
}
