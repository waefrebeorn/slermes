/* gate: record_terminal_result
 * Wired harness: calls verification_record_result
 * (verification_evidence.c) in a fresh temp db_dir per
 * case, mirroring the twin's seams (ledger flag, facts
 * stub). Renders kind|scope|status|exit_code|session|
 * canonical or "None".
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

static const char *cv_kind(verify_kind_t k) {
    switch (k) {
        case VERIFY_KIND_LINT: return "lint";
        case VERIFY_KIND_TYPECHECK: return "typecheck";
        case VERIFY_KIND_BUILD: return "build";
        case VERIFY_KIND_FORMAT: return "format";
        case VERIFY_KIND_CHECK: return "check";
        case VERIFY_KIND_AD_HOC: return "ad_hoc";
        default: return "test";
    }
}

static const char *cv_str(const json_t *o, const char *key, const char *def) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return def;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("record_terminal_result");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *facts = fx ? json_obj_get(fx, "facts") : NULL;
        const json_t *led = fx ? json_obj_get(fx, "ledger") : NULL;
        int ledger = (!led || led->type == JSON_NULL) ? 1 : (led->type == JSON_BOOL && led->bool_val);
        char pack[1200];
        if (!ledger || !facts || facts->type == JSON_NULL || !cv_str(fx, "command", "")[0]) {
            snprintf(pack, sizeof(pack), "None");
        } else {
            const char *command = cv_str(fx, "command", "");
            const char *cwd = cv_str(fx, "cwd", ".");
            const char *session = cv_str(fx, "session_id", NULL);
            const char *output = cv_str(fx, "output", "");
            const json_t *ec = fx ? json_obj_get(fx, "exit_code") : NULL;
            int exit_code = (ec && ec->type == JSON_NUMBER) ? (int)ec->num_val : 0;
            char *vc_owned[32];
            int nvc = 0;
            const json_t *vca = json_obj_get(facts, "verifyCommands");
            if (vca && vca->type == JSON_ARRAY) {
                for (size_t k = 0; k < vca->c.count && nvc < 32; k++) {
                    const json_t *e = vca->c.items[k];
                    if (e && e->type == JSON_STRING && e->str_val) vc_owned[nvc++] = e->str_val;
                }
            }
            const char *root = cv_str(facts, "root", cwd);
            char dbdir[1024];
            char tmpl[1024];
            char tpath[1024];
            const char *td = getenv("TMPDIR");
            if (!td || !td[0]) {
                DWORD tl = GetTempPathA(sizeof(tpath), tpath);
                td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
                if (tl >= sizeof(tpath)) td = ".";
            }
            snprintf(tmpl, sizeof(tmpl), "%swc_rec_%d_%d", td, (int)i, (int)getpid());
            snprintf(dbdir, sizeof(dbdir), "%s", tmpl);
            _mkdir(dbdir);
            verification_evidence_t ev;
            bool ok = verification_record_result(dbdir, command, cwd, session,
                                                 exit_code, output, vc_owned, nvc,
                                                 root, &ev);
            if (!ok || !ev.valid) {
                snprintf(pack, sizeof(pack), "None");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|%s|%d|%s|%s",
                         cv_kind(ev.kind),
                         ev.scope == VERIFY_SCOPE_TARGETED ? "targeted" : "full",
                         ev.status == VERIFY_STATUS_PASSED ? "passed" : "failed",
                         ev.exit_code, ev.session_id, ev.canonical_command);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("record_terminal_result");
    }
    return 0;
}
