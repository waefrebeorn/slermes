/* gate: _normalize_skill_list -- fixtures {"skill":..,"skills":..} */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *cronjobs_normalize_skill_list(const char *skill, const json_t *skills);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_skill_list");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "skill") : NULL;
        json_t *skills = fx ? json_obj_get(fx, "skills") : NULL;
        const char *skill_c = (sv && sv->type == JSON_STRING) ? sv->str_val : NULL;
        json_t *r = cronjobs_normalize_skill_list(skill_c, skills);
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (r) json_free(r);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_skill_list");
    }
    return 0;
}
