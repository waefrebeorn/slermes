/* gate: _handle_model_options */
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
        WCUP_BEGIN("_handle_model_options");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *q = json_obj_get(fx, "query");
            const char *tag = (json_obj_get(fx, "payload_tag") && json_obj_get(fx, "payload_tag")->type == JSON_STRING) ? json_obj_get(fx, "payload_tag")->str_val : "";
            int refresh = 0;
            int include_unc = 1;
            if (q && q->type == JSON_OBJECT) {
                json_t *rv = json_obj_get(q, "refresh");
                if (rv && rv->type == JSON_STRING) {
                    char lb[64];
                    size_t li = 0;
                    const char *s = rv->str_val;
                    while (*s && isspace((unsigned char)*s)) s++;
                    for (; s[li] && li < sizeof(lb) - 1; li++) lb[li] = tolower((unsigned char)s[li]);
                    lb[li] = '\0';
                    while (li > 0 && isspace((unsigned char)lb[li - 1])) lb[--li] = '\0';
                    refresh = (!strcmp(lb, "1") || !strcmp(lb, "true") || !strcmp(lb, "yes") || !strcmp(lb, "on")) ? 1 : 0;
                }
                json_t *iv = json_obj_get(q, "include_unconfigured");
                if (iv && iv->type == JSON_STRING) {
                    char lb[64];
                    size_t li = 0;
                    const char *s = iv->str_val;
                    while (*s && isspace((unsigned char)*s)) s++;
                    for (; s[li] && li < sizeof(lb) - 1; li++) lb[li] = tolower((unsigned char)s[li]);
                    lb[li] = '\0';
                    while (li > 0 && isspace((unsigned char)lb[li - 1])) lb[--li] = '\0';
                    if (!strcmp(lb, "0") || !strcmp(lb, "false") || !strcmp(lb, "no") || !strcmp(lb, "off")) include_unc = 0;
                    else if (!strcmp(lb, "1") || !strcmp(lb, "true") || !strcmp(lb, "yes") || !strcmp(lb, "on")) include_unc = 1;
                }
            }
            snprintf(pack, sizeof(pack), "%s|%s|%s", tag, refresh ? "True" : "False", include_unc ? "True" : "False");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_handle_model_options");
    }
    return 0;
}
