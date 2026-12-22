/* gate: _insert_evidence
 * Wired harness: fabricates a verification_evidence_t from
 * the fixture (mirroring the twin's VerificationEvidence
 * construction) and calls verify_insert_evidence in a fresh
 * temp db_dir. Renders the evidence projection.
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

static const char *ie_kind_str(verify_kind_t k) {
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

static verify_kind_t ie_kind_parse(const char *s) {
    if (strcmp(s, "lint") == 0) return VERIFY_KIND_LINT;
    if (strcmp(s, "typecheck") == 0) return VERIFY_KIND_TYPECHECK;
    if (strcmp(s, "build") == 0) return VERIFY_KIND_BUILD;
    if (strcmp(s, "format") == 0) return VERIFY_KIND_FORMAT;
    if (strcmp(s, "check") == 0) return VERIFY_KIND_CHECK;
    if (strcmp(s, "ad_hoc") == 0) return VERIFY_KIND_AD_HOC;
    if (strcmp(s, "verify") == 0) return VERIFY_KIND_VERIFY;
    return VERIFY_KIND_TEST;
}

static const char *ie_str(const json_t *o, const char *key, const char *def) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return def;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_insert_evidence");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        verification_evidence_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.valid = true;
        snprintf(ev.command, sizeof(ev.command), "%s", ie_str(fx, "command", ""));
        snprintf(ev.canonical_command, sizeof(ev.canonical_command), "%s", ie_str(fx, "canonical_command", ""));
        ev.kind = ie_kind_parse(ie_str(fx, "kind", "test"));
        ev.scope = strcmp(ie_str(fx, "scope", "full"), "targeted") == 0 ? VERIFY_SCOPE_TARGETED : VERIFY_SCOPE_FULL;
        ev.status = strcmp(ie_str(fx, "status", "passed"), "failed") == 0 ? VERIFY_STATUS_FAILED : VERIFY_STATUS_PASSED;
        {
            const json_t *ec = fx ? json_obj_get(fx, "exit_code") : NULL;
            ev.exit_code = (ec && ec->type == JSON_NUMBER) ? (int)ec->num_val : 0;
        }
        snprintf(ev.cwd, sizeof(ev.cwd), "%s", ie_str(fx, "cwd", "."));
        snprintf(ev.root, sizeof(ev.root), "%s", ie_str(fx, "root", "r"));
        snprintf(ev.session_id, sizeof(ev.session_id), "%s", ie_str(fx, "session_id", "default"));
        snprintf(ev.output_summary, sizeof(ev.output_summary), "%s", ie_str(fx, "output_summary", ""));
        char tpath[1024];
        const char *td = getenv("TMPDIR");
        if (!td || !td[0]) {
            DWORD tl = GetTempPathA(sizeof(tpath), tpath);
            td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
            if (tl >= sizeof(tpath)) td = ".";
        }
        char dbdir[1024];
        snprintf(dbdir, sizeof(dbdir), "%swc_ins_%d_%d", td, (int)i, (int)getpid());
        _mkdir(dbdir);
        bool ok = verify_insert_evidence(dbdir, &ev);
        char pack[1200];
        if (!ok) {
            snprintf(pack, sizeof(pack), "exc:insert_failed");
        } else {
            snprintf(pack, sizeof(pack), "%s|%s|%s|%d|%s|%s",
                     ie_kind_str(ev.kind),
                     ev.scope == VERIFY_SCOPE_TARGETED ? "targeted" : "full",
                     ev.status == VERIFY_STATUS_PASSED ? "passed" : "failed",
                     ev.exit_code, ev.session_id, ev.canonical_command);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_insert_evidence");
    }
    return 0;
}
