/* gate: _copy_auth_file
 *
 * The C body was `void copy_auth_file(...) {}` -- a NO-OP. Callers believed the auth state had been
 * snapshotted; nothing had happened. This gate builds a real source tree per fixture, copies it, and
 * reports (a) whether the call reported success and (b) what actually landed in the destination.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"
#include "json.h"
#include "sqlite3.h"

extern char *bcd_copy_auth_file(const char *src_file, const char *dst_file, double deadline_s);

static void base_path(char *out, size_t cap, const char *argv0, const char *cse)
{
    char dir[900];
    snprintf(dir, sizeof dir, "%s", argv0 ? argv0 : ".");
    char *slash = strrchr(dir, '/');
    char *bslash = strrchr(dir, '\\');
    if (bslash && (!slash || bslash > slash)) slash = bslash;
    if (slash) *slash = '\0';
    snprintf(out, cap, "%s/home_watercup/auth_%s", dir, cse);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) { fprintf(stderr, "bad fixture: %s\n", argv[i]); if (err) free(err); return 2; }
        json_t *jc = json_obj_get(obj, "case");
        const char *cse = (jc && jc->str_val) ? jc->str_val : "x";
        json_t *jn = json_obj_get(obj, "name");
        const char *name = (jn && jn->str_val) ? jn->str_val : "Preferences";
        json_t *jr = json_obj_get(obj, "rows");
        long rows = (jr && jr->type == JSON_NUMBER) ? (long)jr->num_val : 0;
        char root[1024], src[1200], dst[1200];
        base_path(root, sizeof root, argv[0], cse);
        mkdir(root);
        snprintf(src, sizeof src, "%s/src/%s", root, name);
        snprintf(dst, sizeof dst, "%s/dst/%s", root, name);
        /* parent for src */
        char sparent[1200]; snprintf(sparent, sizeof sparent, "%s/src", root); mkdir(sparent);
        remove(src); remove(dst);

        if (rows > 0) {
            sqlite3 *db = NULL;
            if (sqlite3_open(src, &db) == SQLITE_OK) {
                sqlite3_exec(db, "CREATE TABLE t(v INTEGER);", NULL, NULL, NULL);
                for (long k = 0; k < rows; k++) {
                    char sql[128];
                    snprintf(sql, sizeof sql, "INSERT INTO t(v) VALUES(%ld);", k);
                    sqlite3_exec(db, sql, NULL, NULL, NULL);
                }
                sqlite3_close(db);
            }
        } else if (strcmp(name, "missing") != 0) {
            FILE *f = fopen(src, "wb");
            if (f) { fputs("{\"k\":1}", f); fclose(f); }
        }

        WCUP_BEGIN("copy_auth_file");
        char *reason = bcd_copy_auth_file(src, dst, 0);
        char line[2048];
        if (reason) {
            /* The message embeds absolute paths; only the FACT and the destination state matter here. */
            snprintf(line, sizeof line, "case=%s;ok=0;dst_exists=%d", cse, 0);
        } else {
            int exists = 0;
            long count = -1;
            FILE *f = fopen(dst, "rb");
            if (f) { exists = 1; fclose(f); }
            if (exists && rows > 0) {
                sqlite3 *db = NULL;
                if (sqlite3_open(dst, &db) == SQLITE_OK) {
                    sqlite3_stmt *st = NULL;
                    if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM t;", -1, &st, NULL) == SQLITE_OK
                        && sqlite3_step(st) == SQLITE_ROW) count = sqlite3_column_int64(st, 0);
                    sqlite3_finalize(st);
                    sqlite3_close(db);
                }
            } else if (exists) {
                count = 0;
            }
            snprintf(line, sizeof line, "case=%s;ok=1;dst_exists=%d;rows=%ld", cse, exists, count);
        }
        WCUP_VALSTR(line);
        free(reason);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("copy_auth_file");
    }
    return 0;
}
