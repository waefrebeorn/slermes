/* gate: _last_used_profile
 *
 * The stub returned "default" for every src -- which is ALSO the fallback, so it looked right on a
 * fresh profile and silently wrong on any machine whose session lives in another profile.
 *
 * Each fixture describes a synthetic browser profile tree and both sides build it identically:
 *   {"case": "a", "local_state": "<json text>" | null, "dirs": ["Profile 6"]}
 * The two sides build SEPARATE trees (lstate_<case>_c / lstate_<case>_py) under
 * tests/watercup/build/home_watercup: the runner can execute the harness and the twin at the same
 * time, and a shared tree let one side rewrite "Local State" while the other was reading it -- case a
 * failed intermittently with Default while the same exe answered Profile 6 when run alone.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"
#include "json.h"

extern char *bcd_last_used_profile(const char *src);

/* The tree is anchored to the harness binary's own directory, not to the cwd: the runner does not
 * necessarily start in the repo root, and a relative base silently failed to create the fixture tree
 * there -- every case that EXPECTS the fallback still matched, so only case a showed it. */
static void base_path(char *out, size_t cap, const char *argv0, const char *cse)
{
    char dir[900];
    snprintf(dir, sizeof dir, "%s", argv0 ? argv0 : ".");
    char *slash = strrchr(dir, '/');
    char *bslash = strrchr(dir, '\\');
    if (bslash && (!slash || bslash > slash)) slash = bslash;
    if (slash) *slash = '\0';
    snprintf(out, cap, "%s/home_watercup/lstate_%s_c", dir, cse);
}

static void ensure_dir(const char *path)
{
#ifdef _WIN32
    mkdir(path);
#else
    mkdir(path, 0755);
#endif
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) {
            fprintf(stderr, "bad fixture: %s\n", argv[i]);
            if (err) free(err);
            return 2;
        }
        json_t *jc = json_obj_get(obj, "case");
        const char *cse = (jc && jc->type == JSON_STRING && jc->str_val) ? jc->str_val : "x";
        char src[1024];
        base_path(src, sizeof src, argv[0], cse);
        ensure_dir(src);
        json_t *jd = json_obj_get(obj, "dirs");
        if (jd && jd->type == JSON_ARRAY) {
            size_t n = json_len(jd);
            for (size_t k = 0; k < n; k++) {
                json_t *e = json_get(jd, k);
                if (e && e->type == JSON_STRING && e->str_val) {
                    char sub[1400];
                    snprintf(sub, sizeof sub, "%s/%s", src, e->str_val);
                    ensure_dir(sub);
                }
            }
        }
        json_t *jl = json_obj_get(obj, "local_state");
        char ls[1400];
        snprintf(ls, sizeof ls, "%s/Local State", src);
        remove(ls);
        if (jl && jl->type == JSON_STRING && jl->str_val) {
            FILE *f = fopen(ls, "wb");
            if (f) { fputs(jl->str_val, f); fclose(f); }
        }
        WCUP_BEGIN("last_used_profile");
        char *r = bcd_last_used_profile(src);
        char line[1500];
        snprintf(line, sizeof line, "case=%s;last=%s", cse, r ? r : "<null>");
        WCUP_VALSTR(line);
        free(r);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("last_used_profile");
    }
    return 0;
}
