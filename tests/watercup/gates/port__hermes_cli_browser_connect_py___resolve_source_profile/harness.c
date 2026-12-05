/* gate: _resolve_source_profile
 *
 * (profile_dir_name, error). A pin that does not exist under src FAILS CLOSED -- falling back would
 * browse as the wrong identity. The stub returned "default" unconditionally, so the fail-closed path
 * and the error text were never observed.
 *
 * Fixtures: {"case","pin"|null,"dirs":[..],"local_state"|null}. Each side builds its OWN tree
 * (lstate_<case>_c / _py) because the runner can run the harness and the twin concurrently; the tree
 * is anchored to the binary's directory because the runner's cwd is not necessarily the repo root.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"
#include "json.h"

extern char *bcd_resolve_source_profile(const char *src, const char *pin);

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

/* The error text embeds src twice; the absolute path is an environment fact, so both sides show
 * <SRC> and the wording is what gets compared. */
/* The error text embeds the profile path, and the escaping depth depends on how many repr() layers
 * the reference message went through (one, two or four backslashes per separator). Rather than guess,
 * normalise the whole QUOTED TOKEN that contains the case directory: the absolute path is an
 * environment fact, the wording is what gets compared. */
static void norm_src(char *s, const char *cse)
{
    char needle[128];
    snprintf(needle, sizeof needle, "lstate_%s_", cse);
    char *hit;
    while ((hit = strstr(s, needle)) != NULL) {
        char *open = hit;
        while (open > s && *open != '\'') open--;
        char *close = hit;
        while (*close && *close != '\'') close++;
        if (*close) close++;
        size_t tail = strlen(close);
        /* Move the tail to open+5 and copy 5 bytes: <SRC> is exactly 5 characters, so the
         * terminator must land where the moved tail begins (open+6 left one stale byte behind: "<SRC>s."). */
        memmove(open + 5, close, tail + 1);
        memcpy(open, "<SRC>", 5);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) { fprintf(stderr, "bad fixture: %s\n", argv[i]); if (err) free(err); return 2; }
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
        char ls[1400];
        snprintf(ls, sizeof ls, "%s/Local State", src);
        remove(ls);
        json_t *jl = json_obj_get(obj, "local_state");
        if (jl && jl->type == JSON_STRING && jl->str_val) {
            FILE *f = fopen(ls, "wb");
            if (f) { fputs(jl->str_val, f); fclose(f); }
        }
        json_t *jp = json_obj_get(obj, "pin");
        const char *pin = (jp && jp->type == JSON_STRING) ? (jp->str_val ? jp->str_val : "") : NULL;
        WCUP_BEGIN("resolve_source_profile");
        char *r = bcd_resolve_source_profile(src, pin);
        char line[4096];
        snprintf(line, sizeof line, "case=%s;%s", cse, r ? r : "<null>");
        norm_src(line, cse);
        WCUP_VALSTR(line);
        free(r);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("resolve_source_profile");
    }
    return 0;
}
