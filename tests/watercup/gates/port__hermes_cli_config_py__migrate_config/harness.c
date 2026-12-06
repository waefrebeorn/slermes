/* gate: migrate_config core
 *
 * Fixtures are one JSON params object (see gate note). Pack:
 * "<stdout>\x1f<results dump>\x1f<persisted>|<persist cfg dump>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *config_migrate_config_core(int interactive, int quiet,
                                        long stamp, long latest,
                                        int sanitize_fixes,
                                        long migrations_failed,
                                        const json_t *mig_warnings,
                                        const json_t *mcp_warnings,
                                        const json_t *toolset_warnings,
                                        const json_t *offer_warnings,
                                        const json_t *skill_offer_warnings,
                                        const json_t *missing_env,
                                        const json_t *missing_fields,
                                        const json_t *skill_vars,
                                        const json_t *raw_cfg,
                                        const char *display_home,
                                        int *out_persisted, json_t **out_persist_cfg,
                                        char *out_text, size_t out_text_sz);

static long jlong(const json_t *o, const char *k, long dflt) {
    json_t *v = (o && o->type == JSON_OBJECT) ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_NUMBER) ? (long)v->num_val : dflt;
}
static int jbool(const json_t *o, const char *k) {
    json_t *v = (o && o->type == JSON_OBJECT) ? json_obj_get(o, k) : NULL;
    if (v && v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    if (v && v->type == JSON_NUMBER) return v->num_val != 0;
    return 0;
}
static const char *jstr2(const json_t *o, const char *k) {
    json_t *v = (o && o->type == JSON_OBJECT) ? json_obj_get(o, k) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("migrate_config");
        char *err = NULL;
        json_t *params = json_parse(argv[i], &err);
        char *res = NULL;
        char textbuf[32768];
        textbuf[0] = '\0';
        int persisted = 0;
        json_t *persist_cfg = NULL;
        if (params) {
            res = config_migrate_config_core(
                jbool(params, "interactive"), jbool(params, "quiet"),
                jlong(params, "stamp", -1), jlong(params, "latest", 0),
                (int)jlong(params, "sanitize", 0), jlong(params, "mig_failed", 0),
                json_obj_get(params, "mig_warn"), json_obj_get(params, "mcp_warn"),
                json_obj_get(params, "toolset_warn"), json_obj_get(params, "offer_warn"),
                json_obj_get(params, "skill_warn"), json_obj_get(params, "missing_env"),
                json_obj_get(params, "missing_fields"), json_obj_get(params, "skill_vars"),
                json_obj_get(params, "raw"), jstr2(params, "display_home"),
                &persisted, &persist_cfg, textbuf, sizeof(textbuf));
        }
        char *pdump = persist_cfg ? json_dumps_default(persist_cfg) : NULL;
        char pack[65536];
        snprintf(pack, sizeof(pack), "%s\x1f%s\x1f%d|%s", textbuf, res ? res : "NULL",
                 persisted, pdump ? pdump : "");
        WCUP_VALSTR(pack);
        free(res); free(pdump);
        if (persist_cfg) json_free(persist_cfg);
        if (params) json_free(params);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("migrate_config");
    }
    return 0;
}
