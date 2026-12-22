/* gate: port__tools_blueprints_py__register_blueprint_suggestion
 * Wired harness (was a traced copy with walker crossing over
 * junk fixtures). Materializes a temp SLERMES_HOME with an
 * optional seeded cron/suggestions.json, calls the real
 * port, then renders the stored record's projection
 * title|description|source|dedup_key|status (id/created_at/
 * job_spec excluded -- nondeterministic / port-supplied
 * fields), or "" when skipped. Mirrors the twin.
 * Fixture: {"skill":..,"schedule":..,"deliver":..,"store_hex":..}
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"
#include "slermes_json.h"

extern int cli_tools_blueprints_register_blueprint_suggestion(
    const char *skill_name, const char *schedule, const char *deliver,
    int *registered_out);

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static const char *fx_str(json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cli_tools_blueprints_register_blueprint_suggestion");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_bp_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    char cdir[1100];
    snprintf(cdir, sizeof(cdir), "%s/cron", home);
    mkdir(cdir);
    char spath[1200];
    snprintf(spath, sizeof(spath), "%s/suggestions.json", cdir);
    unlink(spath);
    const char *hx = fx_str(fx, "store_hex");
    if (hx && *hx) {
        FILE *f = fopen(spath, "wb");
        if (f) {
            for (const char *p = hx; p[0] && p[1]; p += 2) {
                unsigned char b = (unsigned char)((hexval(p[0]) << 4) | hexval(p[1]));
                fputc(b, f);
            }
            fclose(f);
        }
    }
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    const char *skill = fx_str(fx, "skill");
    const char *sched = fx_str(fx, "schedule");
    const char *del = fx_str(fx, "deliver");
    int registered = 0;
    int rc = cli_tools_blueprints_register_blueprint_suggestion(
        skill ? skill : "", sched ? sched : "", del ? del : "", &registered);
    char pack[2048];
    pack[0] = '\0';
    if (rc == 0 && registered) {
        FILE *f = fopen(spath, "rb");
        if (f) {
            char content[16384];
            size_t nr = fread(content, 1, sizeof(content) - 1, f);
            content[nr] = '\0';
            fclose(f);
            char *e2 = NULL;
            json_t *root = json_parse(content, &e2);
            free(e2);
            json_t *list = root ? json_obj_get(root, "suggestions") : NULL;
            char dedup[512];
            snprintf(dedup, sizeof(dedup), "blueprint:%s:%s",
                     skill ? skill : "", sched ? sched : "");
            int done = 0;
            if (list && list->type == JSON_ARRAY) {
                for (size_t i = 0; i < json_len(list) && !done; i++) {
                    json_t *rec = json_get(list, i);
                    const json_t *dk = rec ? json_obj_get(rec, "dedup_key") : NULL;
                    if (dk && dk->type == JSON_STRING && dk->str_val &&
                        strcmp(dk->str_val, dedup) == 0) {
                        const char *t = fx_str(rec, "title");
                        const char *d = fx_str(rec, "description");
                        const char *s = fx_str(rec, "source");
                        const char *st = fx_str(rec, "status");
                        snprintf(pack, sizeof(pack), "%s|%s|%s|%s|%s",
                                 t ? t : "", d ? d : "", s ? s : "",
                                 dk->str_val, st ? st : "");
                        done = 1;
                    }
                }
            }
            if (root) json_free(root);
        }
    }
    WCUP_VALSTR(pack);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cli_tools_blueprints_register_blueprint_suggestion");
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cli_tools_blueprints_register_blueprint_suggestion <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
