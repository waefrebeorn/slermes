/* gate: _prune_old_events
 * Wired harness: seeds a fresh temp libdb store with crafted
 * records mirroring the twin's SQL seeding (explicit events/
 * state, or a generated run), calls verify_prune_old_events,
 * and renders count|first-status|last-status|state-exists|
 * total for the target (session,root).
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
#include "db.h"

static const char *pe_str(const json_t *o, const char *key, const char *def) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (v && v->type == JSON_STRING && v->str_val) return v->str_val;
    return def;
}

static char *pe_key(const char *sid, const char *root) {
    char *k = (char*)malloc(strlen(sid) + strlen(root) + 16);
    sprintf(k, "verify:%s:%s", sid, root);
    return k;
}

/* Append one crafted event object to buf (JSON array text). */
static void pe_append_event(char *buf, size_t bufsz, const char *at, const char *status, int first) {
    char one[512];
    snprintf(one, sizeof(one),
             "{\"created_at\":\"%s\",\"status\":\"%s\",\"command\":\"pytest\",\"canonical_command\":\"pytest\",\"kind\":\"test\",\"scope\":\"full\",\"exit_code\":0,\"cwd\":\".\",\"output_summary\":\"\"}",
             at, status);
    strncat(buf, first ? "[" : ",", bufsz - strlen(buf) - 1);
    strncat(buf, one, bufsz - strlen(buf) - 1);
}

static void pe_seed_key(db_t *db, const json_t *kobj) {
    const char *sid = pe_str(kobj, "sid", "s");
    const char *root = pe_str(kobj, "root", "r");
    char *key = pe_key(sid, root);
    char *buf = (char*)malloc(1 << 20);
    buf[0] = '\0';
    const json_t *evs = json_obj_get(kobj, "events");
    int first = 1;
    if (evs && evs->type == JSON_ARRAY) {
        for (size_t i = 0; i < evs->c.count; i++) {
            const json_t *e = evs->c.items[i];
            pe_append_event(buf, 1 << 20, pe_str(e, "at", ""), pe_str(e, "status", "passed"), first);
            first = 0;
        }
    }
    strncat(buf, "]", (1 << 20) - strlen(buf) - 1);
    if (first) strcpy(buf, "[]");
    db_save(db, key, buf);
    free(buf);
    const json_t *st = json_obj_get(kobj, "state");
    if (st && st->type == JSON_OBJECT) {
        char *ek = (char*)malloc(strlen(key) + 9);
        sprintf(ek, "%s:edited", key);
        const json_t *ea = json_obj_get(st, "edited_at");
        char rec[512];
        if (ea && ea->type == JSON_STRING && ea->str_val)
            snprintf(rec, sizeof(rec), "{\"edited_at\":\"%s\",\"changed_paths\":[]}", ea->str_val);
        else
            snprintf(rec, sizeof(rec), "{\"edited_at\":null,\"changed_paths\":[]}");
        db_save(db, ek, rec);
        free(ek);
    }
    free(key);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_prune_old_events");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char tpath[1024];
        const char *td = getenv("TMPDIR");
        if (!td || !td[0]) {
            DWORD tl = GetTempPathA(sizeof(tpath), tpath);
            td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
            if (tl >= sizeof(tpath)) td = ".";
        }
        char dbdir[1024];
        snprintf(dbdir, sizeof(dbdir), "%swc_prune_%d_%d", td, (int)i, (int)getpid());
        _mkdir(dbdir);
        db_t *db = db_open(dbdir, &err);
        free(err); err = NULL;
        const char *tsid = "s";
        const char *troot = "r";
        const json_t *tgt = fx ? json_obj_get(fx, "target") : NULL;
        if (tgt) { tsid = pe_str(tgt, "sid", "s"); troot = pe_str(tgt, "root", "r"); }
        /* seed: explicit keys, then generated run (mirrors twin) */
        const json_t *keys = fx ? json_obj_get(fx, "keys") : NULL;
        if (db && keys && keys->type == JSON_ARRAY) {
            for (size_t k = 0; k < keys->c.count; k++)
                pe_seed_key(db, keys->c.items[k]);
        }
        const json_t *gen = fx ? json_obj_get(fx, "gen") : NULL;
        if (db && gen && gen->type == JSON_OBJECT) {
            const json_t *nv = json_obj_get(gen, "n");
            int n = (nv && nv->type == JSON_NUMBER) ? (int)nv->num_val : 0;
            const char *gsid = pe_str(gen, "sid", "s");
            const char *groot = pe_str(gen, "root", "r");
            char *gkey = pe_key(gsid, groot);
            char *buf = (char*)malloc(1 << 21);
            buf[0] = '\0';
            for (int e = 0; e < n; e++) {
                char at[64];
                snprintf(at, sizeof(at), "2026-12-08T00:00:00.%06d+00:00", e);
                const char *st = (e == n - 1) ? pe_str(gen, "last_status", "passed")
                                               : pe_str(gen, "status", "passed");
                pe_append_event(buf, 1 << 21, at, st, e == 0);
            }
            strncat(buf, "]", (1 << 21) - strlen(buf) - 1);
            if (n == 0) strcpy(buf, "[]");
            db_save(db, gkey, buf);
            free(buf);
            free(gkey);
        }
        if (db) db_close(db);
        bool ok = verify_prune_old_events(dbdir, tsid, troot);
        char pack[512];
        if (!ok) {
            snprintf(pack, sizeof(pack), "exc:prune_failed");
        } else {
            db_t *db2 = db_open(dbdir, &err);
            free(err); err = NULL;
            char *tkey = pe_key(tsid, troot);
            char *ekey = (char*)malloc(strlen(tkey) + 9);
            sprintf(ekey, "%s:edited", tkey);
            char *raw = db2 ? db_load(db2, tkey, &err) : NULL;
            free(err); err = NULL;
            int count = 0;
            char first_s[64] = "";
            char last_s[64] = "";
            int total = 0;
            if (raw) {
                json_t *arr = json_parse(raw, &err);
                free(err); err = NULL;
                if (arr && arr->type == JSON_ARRAY) {
                    count = (int)arr->c.count;
                    total += count;
                    if (count > 0) {
                        const json_t *f0 = arr->c.items[0];
                        const json_t *l0 = arr->c.items[count - 1];
                        snprintf(first_s, sizeof(first_s), "%s", pe_str(f0, "status", ""));
                        snprintf(last_s, sizeof(last_s), "%s", pe_str(l0, "status", ""));
                    }
                }
                if (arr) json_free(arr);
                free(raw);
            }
            /* total across the other seeded keys */
            if (db2 && keys && keys->type == JSON_ARRAY) {
                for (size_t k = 0; k < keys->c.count; k++) {
                    const json_t *ko = keys->c.items[k];
                    char *kk = pe_key(pe_str(ko, "sid", "s"), pe_str(ko, "root", "r"));
                    if (strcmp(kk, tkey) == 0) { free(kk); continue; }
                    char *r2 = db_load(db2, kk, &err);
                    free(err); err = NULL;
                    if (r2) {
                        json_t *a2 = json_parse(r2, &err);
                        free(err); err = NULL;
                        if (a2 && a2->type == JSON_ARRAY) total += (int)a2->c.count;
                        if (a2) json_free(a2);
                        free(r2);
                    }
                    free(kk);
                }
            }
            int has_state = (db2 && db_exists(db2, ekey)) ? 1 : 0;
            if (db2) db_close(db2);
            free(tkey);
            free(ekey);
            snprintf(pack, sizeof(pack), "%d|%s|%s|%d|%d", count, first_s, last_s, has_state, total);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prune_old_events");
    }
    return 0;
}
