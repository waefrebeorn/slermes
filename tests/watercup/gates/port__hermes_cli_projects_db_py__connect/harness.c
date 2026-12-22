/* gate: port__hermes_cli_projects_db_py__connect
 * Wired harness (was a traced copy; the twin rendered the
 * live Connection object -- GATE DEFECT). Materializes a
 * temp DB path per fixture kind, calls pdb_connect, then
 * renders rc|sorted-tables|projects-columns via sqlite,
 * mirroring the twin's projection.
 * Kinds: fresh (no file), legacy (pre-created minimal
 * projects table -- exercises optional-column migration).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"
#include "sqlite3.h"

extern int pdb_connect(const char *db_path);

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static void run_one(const char *arg) {
    WCUP_BEGIN("pdb_connect");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    const char *kind = "fresh";
    const json_t *kv = fx ? json_obj_get(fx, "kind") : NULL;
    if (kv && kv->type == JSON_STRING && kv->str_val) kind = kv->str_val;
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char dbpath[1100];
    snprintf(dbpath, sizeof(dbpath), "%swc_pdb_%d.db", td, (int)getpid());
    unlink(dbpath);
    if (strcmp(kind, "legacy") == 0) {
        sqlite3 *c = NULL;
        if (sqlite3_open(dbpath, &c) == SQLITE_OK && c) {
            sqlite3_exec(c,
                "CREATE TABLE projects (id TEXT PRIMARY KEY, slug TEXT NOT NULL UNIQUE,"
                " name TEXT NOT NULL, created_at INTEGER NOT NULL);",
                NULL, NULL, NULL);
            sqlite3_close(c);
        }
    }
    int rc = pdb_connect(dbpath);
    char pack[2048];
    snprintf(pack, sizeof(pack), "%d|", rc);
    if (rc == 0) {
        sqlite3 *c = NULL;
        if (sqlite3_open(dbpath, &c) == SQLITE_OK && c) {
            char *tables[64];
            int nt = 0;
            sqlite3_stmt *st = NULL;
            if (sqlite3_prepare_v2(c,
                    "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%'",
                    -1, &st, NULL) == SQLITE_OK) {
                while (sqlite3_step(st) == SQLITE_ROW && nt < 64) {
                    const unsigned char *nm = sqlite3_column_text(st, 0);
                    tables[nt++] = strdup(nm ? (const char *)nm : "");
                }
                sqlite3_finalize(st);
            }
            qsort(tables, nt, sizeof(char *), cmp_str);
            for (int i = 0; i < nt; i++) {
                if (i) strcat(pack, ",");
                strcat(pack, tables[i]);
                free(tables[i]);
            }
            strcat(pack, "|");
            if (sqlite3_prepare_v2(c, "PRAGMA table_info(projects)", -1, &st, NULL) == SQLITE_OK) {
                int first = 1;
                while (sqlite3_step(st) == SQLITE_ROW) {
                    const unsigned char *nm = sqlite3_column_text(st, 1);
                    if (!first) strcat(pack, ",");
                    first = 0;
                    strcat(pack, nm ? (const char *)nm : "");
                }
                sqlite3_finalize(st);
            }
            sqlite3_close(c);
        }
    }
    WCUP_VALSTR(pack);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("pdb_connect");
    unlink(dbpath);
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s pdb_connect <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
