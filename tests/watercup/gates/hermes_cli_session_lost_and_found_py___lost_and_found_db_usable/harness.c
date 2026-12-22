/* gate: hermes_cli_session_lost_and_found_py___lost_and_found_db_usable
 * Wired harness: materializes a temp file per fixture kind
 * (absent / empty / sqlite-with-table), mirroring the twin,
 * then calls laf_lost_and_found_db_usable(path).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"
#include "sqlite3.h"

extern int laf_lost_and_found_db_usable(const char *input);

static void trace_one(const char *input) {
    WCUP_BEGIN("laf_lost_and_found_db_usable");
    char *err = NULL;
    json_t *fx = json_parse(input, &err);
    const char *kind = "absent";
    const json_t *kv = fx ? json_obj_get(fx, "kind") : NULL;
    if (kv && kv->type == JSON_STRING && kv->str_val) kind = kv->str_val;
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char path[1100];
    snprintf(path, sizeof(path), "%swc_laf_%d.db", td, (int)getpid());
    unlink(path);
    if (strcmp(kind, "empty") == 0) {
        FILE *f = fopen(path, "wb");
        if (f) fclose(f);
    } else if (strcmp(kind, "table") == 0) {
        sqlite3 *c = NULL;
        if (sqlite3_open(path, &c) == SQLITE_OK && c) {
            char *em = NULL;
            sqlite3_exec(c, "CREATE TABLE t(x)", NULL, NULL, &em);
            sqlite3_free(em);
            sqlite3_close(c);
        }
    }
    int result = laf_lost_and_found_db_usable(path);
    WCUP_VALINT(result);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("laf_lost_and_found_db_usable");
    unlink(path);
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s laf_lost_and_found_db_usable <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        trace_one(argv[i]);
    }
    return 0;
}
