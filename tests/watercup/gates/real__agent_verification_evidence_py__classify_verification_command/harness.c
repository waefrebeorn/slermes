/* gate: classify_verification_command
 * Wired harness: calls verification_classify
 * (verification_evidence.c) mirroring the twin's facts stub:
 * fixture facts=None -> render "None" without calling (the
 * Python entry returns None before classifying); otherwise
 * verify_commands/root come from facts (root falls back to
 * cwd, mirroring _root_for for the ad-hoc arm). Renders
 * kind|scope|status|canonical_command or "None".
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
        WCUP_BEGIN("classify_verification_command");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *facts = fx ? json_obj_get(fx, "facts") : NULL;
        char pack[1200];
        if (!facts || facts->type == JSON_NULL) {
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
            verification_evidence_t ev;
            verification_classify(command, cwd, session, exit_code, output,
                                  vc_owned, nvc, root, &ev);
            if (!ev.valid) {
                snprintf(pack, sizeof(pack), "None");
            } else {
                snprintf(pack, sizeof(pack), "%s|%s|%s|%s",
                         cv_kind(ev.kind),
                         ev.scope == VERIFY_SCOPE_TARGETED ? "targeted" : "full",
                         ev.status == VERIFY_STATUS_PASSED ? "passed" : "failed",
                         ev.canonical_command);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("classify_verification_command");
    }
    return 0;
}
