/* gate: verification_status
 * Wired harness: seeds a fresh temp db_dir through the C
 * record/mark ports (mirroring the twin's stubs), then
 * renders status|evidence-kind:status|changed_paths from
 * verification_status_json. Ledger-off / facts-None arms
 * render the Python early-return shapes without calling.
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

static const char *vs_str(const json_t *o, const char *key, const char *def) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return def;
}

static void vs_join_paths(const json_t *arr, char *out, size_t outsz) {
    out[0] = '\0';
    if (!arr || arr->type != JSON_ARRAY) return;
    for (size_t k = 0; k < arr->c.count; k++) {
        const json_t *e = arr->c.items[k];
        if (e && e->type == JSON_STRING && e->str_val) {
            if (out[0]) strncat(out, ",", outsz - strlen(out) - 1);
            strncat(out, e->str_val, outsz - strlen(out) - 1);
        }
    }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("verification_status");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const json_t *facts = fx ? json_obj_get(fx, "facts") : NULL;
        const json_t *led = fx ? json_obj_get(fx, "ledger") : NULL;
        int ledger = (!led || led->type == JSON_NULL) ? 1 : (led->type == JSON_BOOL && led->bool_val);
        char pack[2048];
        if (!ledger) {
            snprintf(pack, sizeof(pack), "disabled|None|");
        } else if (!facts || facts->type == JSON_NULL) {
            snprintf(pack, sizeof(pack), "not_applicable|None|");
        } else {
            const char *root = vs_str(facts, "root", ".");
            char *vc_owned[32];
            int nvc = 0;
            const json_t *vca = json_obj_get(facts, "verifyCommands");
            if (vca && vca->type == JSON_ARRAY) {
                for (size_t k = 0; k < vca->c.count && nvc < 32; k++) {
                    const json_t *e = vca->c.items[k];
                    if (e && e->type == JSON_STRING && e->str_val) vc_owned[nvc++] = e->str_val;
                }
            }
            char tpath[1024];
            const char *td = getenv("TMPDIR");
            if (!td || !td[0]) {
                DWORD tl = GetTempPathA(sizeof(tpath), tpath);
                td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
                if (tl >= sizeof(tpath)) td = ".";
            }
            char dbdir[1024];
            snprintf(dbdir, sizeof(dbdir), "%swc_status_%d_%d", td, (int)i, (int)getpid());
            _mkdir(dbdir);
            const json_t *seed = fx ? json_obj_get(fx, "seed") : NULL;
            if (seed && seed->type == JSON_ARRAY) {
                for (size_t k = 0; k < seed->c.count; k++) {
                    const json_t *op = seed->c.items[k];
                    if (!op || op->type != JSON_OBJECT) continue;
                    const char *kind = vs_str(op, "op", "");
                    if (strcmp(kind, "record") == 0) {
                        const json_t *ec = json_obj_get(op, "exit_code");
                        verification_evidence_t ev;
                        verification_record_result(
                            dbdir, vs_str(op, "command", ""), ".",
                            vs_str(op, "session_id", NULL),
                            (ec && ec->type == JSON_NUMBER) ? (int)ec->num_val : 0,
                            vs_str(op, "output", ""), vc_owned, nvc, root, &ev);
                    } else if (strcmp(kind, "mark") == 0) {
                        const char *po[64];
                        int np = 0;
                        const json_t *pa = json_obj_get(op, "paths");
                        if (pa && pa->type == JSON_ARRAY) {
                            for (size_t m = 0; m < pa->c.count && np < 64; m++) {
                                const json_t *e = pa->c.items[m];
                                if (e && e->type == JSON_STRING && e->str_val) po[np++] = e->str_val;
                            }
                        }
                        verification_mark_edited(dbdir, vs_str(op, "session_id", NULL),
                                                 ".", po, np, root);
                    }
                }
            }
            const char *qsession = vs_str(fx, "session_id", NULL);
            char *sj = verification_status_json(dbdir, qsession, ".", vc_owned, nvc, root);
            char joined[1024];
            joined[0] = '\0';
            const char *st = "";
            char evbuf[256];
            snprintf(evbuf, sizeof(evbuf), "None");
            if (sj) {
                json_t *sv = json_parse(sj, &err);
                free(err); err = NULL;
                if (sv) {
                    st = vs_str(sv, "status", "");
                    const json_t *evj = json_obj_get(sv, "evidence");
                    if (evj && evj->type == JSON_OBJECT) {
                        snprintf(evbuf, sizeof(evbuf), "%s:%s",
                                 vs_str(evj, "kind", ""), vs_str(evj, "status", ""));
                    }
                    vs_join_paths(json_obj_get(sv, "changed_paths"), joined, sizeof(joined));
                    json_free(sv);
                }
                free(sj);
            }
            snprintf(pack, sizeof(pack), "%s|%s|%s", st, evbuf, joined);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("verification_status");
    }
    return 0;
}
