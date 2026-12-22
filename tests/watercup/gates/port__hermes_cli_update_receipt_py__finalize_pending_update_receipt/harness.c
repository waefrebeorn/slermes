/* gate: port__hermes_cli_update_receipt_py__finalize_pending_update_receipt
 * Wired harness (was a traced copy with cross-arg indexing).
 * Per fixture: temp home, begin_update_receipt(), then
 * finalize_pending_update_receipt(code, "") with code -1 for
 * absent (Python None). Renders "<outcome>|<exit_code|absent>"
 * from the persisted latest receipt, or "null".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"
#include "slermes_json.h"


extern char * finalize_pending_update_receipt(int exit_code, const char *stop_reason);
extern void begin_update_receipt(void);
extern char *update_receipt_dir(void);

static void run_one(const char *arg) {
    WCUP_BEGIN("finalize_pending_update_receipt");
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_fin_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    setenv("SLERMES_HOME", home, 1);
    setenv("HERMES_HOME", home, 1);
    int code = -1;
    if (arg && arg[0] == '{') {
        char *err = NULL;
        json_t *fx = json_parse(arg, &err);
        free(err);
        if (fx) {
            const json_t *cv = json_obj_get(fx, "exit_code");
            if (cv && cv->type == JSON_NUMBER) code = (int)json_number_value(cv);
            json_free(fx);
        }
    }
    begin_update_receipt();
    char *p = finalize_pending_update_receipt(code, "");
    if (!p) {
        WCUP_VALSTR("null");
    } else {
        FILE *fh = fopen(p, "rb");
        char txt[65536];
        txt[0] = '\0';
        if (fh) {
            size_t nr = fread(txt, 1, sizeof(txt) - 1, fh);
            txt[nr] = '\0';
            fclose(fh);
        }
        char *err = NULL;
        json_t *rj = json_parse(txt, &err);
        free(err);
        const char *outcome = "?";
        const char *ec = "absent";
        char ecbuf[32];
        if (rj && json_is_object(rj)) {
            const char *o = json_string_value(json_obj_get(rj, "outcome"));
            if (o) outcome = o;
            const json_t *ev = json_obj_get(rj, "exit_code");
            if (ev && ev->type == JSON_NUMBER) {
                snprintf(ecbuf, sizeof(ecbuf), "%lld", (long long)json_number_value(ev));
                ec = ecbuf;
            }
        }
        if (rj) json_free(rj);
        char pack[128];
        snprintf(pack, sizeof(pack), "%s|%s", outcome, ec);
        WCUP_VALSTR(pack);
        free(p);
    }
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("finalize_pending_update_receipt");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s finalize_pending_update_receipt <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
