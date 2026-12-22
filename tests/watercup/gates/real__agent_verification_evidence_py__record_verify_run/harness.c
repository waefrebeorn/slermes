/* gate: record_verify_run
 * Wired harness: calls verification_record_verify_run
 * (verification_evidence.c) in a fresh temp db_dir per case,
 * mirroring the twin's seams (ledger flag; facts root). The
 * default command is NULL here, mirroring the Python default
 * when the fixture omits it. Renders the evidence projection.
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

static const char *vr_kind(verify_kind_t k) {
    switch (k) {
        case VERIFY_KIND_LINT: return "lint";
        case VERIFY_KIND_TYPECHECK: return "typecheck";
        case VERIFY_KIND_BUILD: return "build";
        case VERIFY_KIND_FORMAT: return "format";
        case VERIFY_KIND_CHECK: return "check";
        case VERIFY_KIND_AD_HOC: return "ad_hoc";
        case VERIFY_KIND_VERIFY: return "verify";
        default: return "test";
    }
}

static const char *vr_str(const json_t *o, const char *key, const char *def) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return def;
}

static int vr_has_key(const json_t *o, const char *key) {
    if (!o || o->type != JSON_OBJECT) return 0;
    for (size_t k = 0; k < o->c.count; k++)
        if (strcmp(o->c.keys[k], key) == 0) return 1;
    return 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("record_verify_run");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *led = fx ? json_obj_get(fx, "ledger") : NULL;
        int ledger = (!led || led->type == JSON_NULL) ? 1 : (led->type == JSON_BOOL && led->bool_val);
        char pack[1200];
        if (!ledger) {
            snprintf(pack, sizeof(pack), "None");
        } else {
            const json_t *facts = fx ? json_obj_get(fx, "facts") : NULL;
            const char *root_arg = vr_str(fx, "root", ".");
            const char *root = root_arg;
            if (facts && facts->type == JSON_OBJECT) {
                const char *fr = vr_str(facts, "root", NULL);
                if (fr) root = fr;
            }
            const json_t *okv = fx ? json_obj_get(fx, "ok") : NULL;
            int ok = (okv && okv->type == JSON_BOOL && okv->bool_val) ? 1 : 0;
            const char *command = vr_has_key(fx, "command") ? vr_str(fx, "command", "") : NULL;
            const char *scope = vr_has_key(fx, "scope") ? vr_str(fx, "scope", "") : NULL;
            const char *output = vr_str(fx, "output", "");
            char tpath[1024];
            const char *td = getenv("TMPDIR");
            if (!td || !td[0]) {
                DWORD tl = GetTempPathA(sizeof(tpath), tpath);
                td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
                if (tl >= sizeof(tpath)) td = ".";
            }
            char dbdir[1024];
            snprintf(dbdir, sizeof(dbdir), "%swc_vrun_%d_%d", td, (int)i, (int)getpid());
            _mkdir(dbdir);
            verification_evidence_t ev;
            bool inserted = verification_record_verify_run(
                dbdir, root, vr_str(fx, "session_id", NULL), ok != 0,
                command, scope, output, &ev);
            if (!inserted || !ev.valid) {
                snprintf(pack, sizeof(pack), "None");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|%s|%d|%s|%s",
                         vr_kind(ev.kind),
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
        WCUP_END("record_verify_run");
    }
    return 0;
}
