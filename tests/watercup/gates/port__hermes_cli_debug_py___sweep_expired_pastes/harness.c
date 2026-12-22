/* gate: port__hermes_cli_debug_py___sweep_expired_pastes
 * Wired harness (was a traced copy whose extern decl lied
 * about the port signature -- calling a 5-arg void fn through
 * a 1-arg int decl: UB, hence HARNESS FAIL). Materializes a
 * temp hermes home with pastes/pending.json from the fixture
 * ({"now": t, "entries_hex": "..."}), calls the real port
 * with a deterministic delete seam (url contains "ok"),
 * mirroring the twin's delete_paste stub.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"

extern void debug_sweep_expired_pastes(const char *hermes_home, double now,
                                       int (*delete_cb)(const char *url),
                                       int *out_deleted, int *out_remaining);

static int wc_delete_cb(const char *url) {
    return url && strstr(url, "ok") != NULL;
}

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("debug_sweep_expired_pastes");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
    double now = nv ? json_number_value(nv) : 0.0;
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl = GetTempPathA(sizeof(tpath), tpath);
        td = (tl > 0 && tl < sizeof(tpath)) ? tpath : ".";
        if (tl >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_pastes_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    char pdir[1200];
    snprintf(pdir, sizeof(pdir), "%s/pastes", home);
    mkdir(pdir);
    char pfile[1300];
    snprintf(pfile, sizeof(pfile), "%s/pending.json", pdir);
    unlink(pfile);
    const json_t *hx = fx ? json_obj_get(fx, "entries_hex") : NULL;
    if (hx && hx->type == JSON_STRING && hx->str_val) {
        FILE *f = fopen(pfile, "wb");
        if (f) {
            for (const char *p = hx->str_val; p[0] && p[1]; p += 2) {
                unsigned char b = (unsigned char)((hexval(p[0]) << 4) | hexval(p[1]));
                fputc(b, f);
            }
            fclose(f);
        }
    }
    int deleted = -1, remaining = -1;
    debug_sweep_expired_pastes(home, now, wc_delete_cb, &deleted, &remaining);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d,%d", deleted, remaining);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("debug_sweep_expired_pastes");
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s debug_sweep_expired_pastes <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
