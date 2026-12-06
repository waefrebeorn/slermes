/* gate: port__hermes_cli_config_py__show_config
 *
 * Fixtures are one JSON params object:
 * {cfg, env, paths:{config,env,root}, anthropic, managed_dir,
 *  managed_keys:[], managed_env:[], note, personality, ghost,
 *  skill_vars:[{key,skill,value}]} -- "-" or absent = NULL. Pack stdout.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *config_show_config_core(const json_t *cfg,
                                     const char *config_path, const char *env_path,
                                     const char *project_root,
                                     const json_t *envdict,
                                     const char *anthropic_key,
                                     const char *managed_dir,
                                     const json_t *managed_keys, const json_t *managed_env,
                                     const char *keys_note,
                                     const char *active_personality,
                                     const char *env_ghost,
                                     long default_timeout,
                                     const json_t *skill_vars);

static const char *jstr(const json_t *o, const char *k) {
    json_t *v = (o && o->type == JSON_OBJECT) ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("show_config");
        char *err = NULL;
        json_t *params = json_parse(argv[i], &err);
        json_t *paths = params ? json_obj_get(params, "paths") : NULL;
        char *res = NULL;
        if (params) {
            res = config_show_config_core(
                json_obj_get(params, "cfg"),
                jstr(paths, "config"), jstr(paths, "env"), jstr(paths, "root"),
                json_obj_get(params, "env"),
                jstr(params, "anthropic"),
                jstr(params, "managed_dir"),
                json_obj_get(params, "managed_keys"),
                json_obj_get(params, "managed_env"),
                jstr(params, "note"),
                jstr(params, "personality"),
                jstr(params, "ghost"),
                180,
                json_obj_get(params, "skill_vars"));
        }
        WCUP_VALSTR(res ? res : "NULL");
        free(res);
        if (params) json_free(params);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("show_config");
    }
    return 0;
}
