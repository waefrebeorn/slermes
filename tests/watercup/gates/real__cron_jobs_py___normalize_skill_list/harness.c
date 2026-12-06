/* gate: _normalize_skill_list core -- fixtures "SKILL|SKILLS" JSON */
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
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *err = NULL;
        json_t *skills = NULL;
        char *skill_s = NULL;
        const char *skill_c = NULL;
        if (bar) {
            char *ss = strndup(fix, (size_t)(bar - fix));
            if (strcmp(ss, "null") != 0) {
                char *e2 = NULL;
                json_t *sv = json_parse(ss, &e2);
                if (sv && sv->type == JSON_STRING) skill_s = strdup(sv->str_val ? sv->str_val : "");
                else skill_s = strdup("");
                if (sv) json_free(sv);
                free(e2);
            }
            free(ss);
            skills = json_parse(bar + 1, &err);
            if (skills && skills->type == JSON_NULL) { json_free(skills); skills = NULL; }
        }
        skill_c = skill_s;
        json_t *r = cronjobs_normalize_skill_list(skill_c, skills);
        char *dump = r ? json_dumps_default(r) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump); free(skill_s);
        if (r) json_free(r);
        if (skills) json_free(skills);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_skill_list");
    }
    return 0;
}
