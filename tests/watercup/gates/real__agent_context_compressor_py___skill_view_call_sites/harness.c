/* gate: _skill_view_call_sites */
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
        WCUP_BEGIN("_skill_view_call_sites");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            json_t *turns = json_obj_get(fx, "turns");
            if (turns && turns->type == JSON_ARRAY)
                for (size_t i = 0; i < turns->c.count; i++) {
                    json_t *m = turns->c.items[i];
                    if (!m || m->type != JSON_OBJECT) continue;
                    json_t *tcs = json_obj_get(m, "tool_calls");
                    if (!tcs || tcs->type != JSON_ARRAY) continue;
                    for (size_t j = 0; j < tcs->c.count; j++) {
                        json_t *tc = tcs->c.items[j];
                        if (!tc || tc->type != JSON_OBJECT) continue;
                        json_t *fn = json_obj_get(tc, "function");
                        if (!fn || fn->type != JSON_OBJECT) continue;
                        json_t *nm = json_obj_get(fn, "name");
                        if (!nm || nm->type != JSON_STRING || strcmp(nm->str_val, "skill_view") != 0) continue;
                        json_t *args = json_obj_get(fn, "arguments");
                        json_t *parsed = NULL;
                        char *perr = NULL;
                        if (args && args->type == JSON_STRING) parsed = json_parse(args->str_val, &perr);
                        else if (args && args->type == JSON_OBJECT) parsed = args;
                        const char *sname = NULL;
                        if (parsed && parsed->type == JSON_OBJECT) {
                            json_t *nv = json_obj_get(parsed, "name");
                            if (nv && nv->type == JSON_STRING) sname = nv->str_val;
                        }
                        if (sname) {
                            if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                            strncat(pack, sname, sizeof(pack) - strlen(pack) - 1);
                        }
                        if (parsed && parsed != args) json_free(parsed);
                        free(perr);
                    }
                }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_skill_view_call_sites");
    }
    return 0;
}
