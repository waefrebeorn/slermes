/* gate: _redact_api_error_text */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern void gw_apis_clean_log_core(const char *value, int is_null, long long max_len, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_redact_api_error_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            json_t *lv = json_obj_get(fx, "limit");
            long long lim = (lv && lv->type == JSON_NUMBER) ? (long long)lv->num_val : -1;
            const char *red = (json_obj_get(fx, "redacted") && json_obj_get(fx, "redacted")->type == JSON_STRING ? json_obj_get(fx, "redacted")->str_val : NULL);
            if (!red) red = "";
            if (lim < 0) snprintf(pack, sizeof(pack), "%s", red);
            else {
                /* truncate by codepoints */
                size_t n = 0;
                long long cps = 0;
                for (const unsigned char *p = (const unsigned char *)red; *p && cps < lim; p++) {
                    if ((*p & 0xC0) != 0x80) cps++;
                    if (n < sizeof(pack) - 1) pack[n++] = (char)*p;
                }
                pack[n] = '\0';
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_redact_api_error_text");
    }
    return 0;
}
