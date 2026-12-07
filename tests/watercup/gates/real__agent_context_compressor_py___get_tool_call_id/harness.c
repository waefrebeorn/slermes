/* gate: _get_tool_call_id */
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
        WCUP_BEGIN("_get_tool_call_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        {
            json_t *tc = json_obj_get(fx, "tool_call");
            json_t *v = (tc && tc->type == JSON_OBJECT ? json_obj_get(tc, "call_id") : NULL);
            if (!v || v->type == JSON_NULL) v = (tc && tc->type == JSON_OBJECT ? json_obj_get(tc, "id") : NULL);
            char buf[512] = "";
            if (v && v->type == JSON_STRING) snprintf(buf, sizeof(buf), "%s", v->str_val);
            else if (v && v->type == JSON_NUMBER) snprintf(buf, sizeof(buf), "%lld", (long long)v->num_val);
            else if (v && v->type == JSON_BOOL) snprintf(buf, sizeof(buf), "%s", v->bool_val ? "True" : "False");
            /* strip */
            char *s = buf;
            while (*s && isspace((unsigned char)*s)) s++;
            size_t l = strlen(s);
            while (l > 0 && isspace((unsigned char)s[l - 1])) s[--l] = '\0';
            snprintf(pack, sizeof(pack), "%s", s);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_get_tool_call_id");
    }
    return 0;
}
