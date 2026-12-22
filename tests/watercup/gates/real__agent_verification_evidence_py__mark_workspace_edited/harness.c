/* gate: mark_workspace_edited
 * Wired harness: calls verification_mark_edited
 * (verification_evidence.c) in a fresh temp db_dir per
 * case, mirroring the twin's seams; then reads the stored
 * changed_paths back through verification_status_json and
 * renders sid|comma-joined-paths (fresh DB: stored merge
 * equals the twin's returned sorted set).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"
#include "verification_evidence.h"

static const char *mv_str(const json_t *o, const char *key, const char *def) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return def;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("mark_workspace_edited");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *facts = fx ? json_obj_get(fx, "facts") : NULL;
        const json_t *led = fx ? json_obj_get(fx, "ledger") : NULL;
        int ledger = (!led || led->type == JSON_NULL) ? 1 : (led->type == JSON_BOOL && led->bool_val);
        char pack[2048];
        if (!ledger || !facts || facts->type == JSON_NULL) {
            snprintf(pack, sizeof(pack), "None");
        } else {
            const char *cwd = mv_str(fx, "cwd", ".");
            const char *session = mv_str(fx, "session_id", NULL);
            const char *sid = session ? session : "default";
            const char *paths_owned[64];
            int npaths = 0;
            const json_t *pa = fx ? json_obj_get(fx, "paths") : NULL;
            if (pa && pa->type == JSON_ARRAY) {
                for (size_t k = 0; k < pa->c.count && npaths < 64; k++) {
                    const json_t *e = pa->c.items[k];
                    if (e && e->type == JSON_STRING && e->str_val) paths_owned[npaths++] = e->str_val;
                }
            }
            const char *root = mv_str(facts, "root", cwd);
            char tpath[1024];
            const char *td = getenv("TMPDIR");
            if (!td || !td[0]) {
                DWORD tl = GetTempPathA(sizeof(tpath), tpath);
                td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
                if (tl >= sizeof(tpath)) td = ".";
            }
            char dbdir[1024];
            snprintf(dbdir, sizeof(dbdir), "%swc_mark_%d_%d", td, (int)i, (int)getpid());
            _mkdir(dbdir);
            bool ok = verification_mark_edited(dbdir, session, cwd,
                                               paths_owned, npaths, root);
            if (!ok) {
                snprintf(pack, sizeof(pack), "exc:mark_failed");
            } else {
                char *sj = verification_status_json(dbdir, session, cwd, NULL, 0, root);
                char joined[1536];
                joined[0] = '\0';
                if (sj) {
                    json_t *sv = json_parse(sj, &err);
                    free(err); err = NULL;
                    if (sv) {
                        const json_t *cp = json_obj_get(sv, "changed_paths");
                        if (cp && cp->type == JSON_ARRAY) {
                            for (size_t k = 0; k < cp->c.count; k++) {
                                const json_t *e = cp->c.items[k];
                                if (e && e->type == JSON_STRING && e->str_val) {
                                    if (joined[0]) strncat(joined, ",", sizeof(joined) - strlen(joined) - 1);
                                    strncat(joined, e->str_val, sizeof(joined) - strlen(joined) - 1);
                                }
                            }
                        }
                        json_free(sv);
                    }
                    free(sj);
                }
                snprintf(pack, sizeof(pack), "%s|%s", sid, joined);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("mark_workspace_edited");
    }
    return 0;
}
