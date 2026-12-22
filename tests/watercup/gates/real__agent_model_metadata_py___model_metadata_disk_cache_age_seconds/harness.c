/* gate: real__agent_model_metadata_py___model_metadata_disk_cache_age_seconds
 *
 * Fixture: {"home":..., "mtime_offset": N|null}. The harness creates the memo and utimes it to
 * now + offset (so a FUTURE stamp is testable), then prints round(age) or NONE.
 * mtime_offset null => no file at all.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <utime.h>
#include "watercup.h"
#include "slermes_json.h"
#include <direct.h>

extern int mm_model_metadata_disk_cache_age_seconds(double *out);
extern char *mm_get_model_metadata_cache_path(void);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: <{\"home\":..,\"mtime_offset\":N|null}>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_model_metadata_disk_cache_age_seconds");
        json_t *spec = json_parse(argv[i], NULL);
        char home[512];
        snprintf(home, sizeof home, "%s/wc_age_%d", getenv("TEMP") ? getenv("TEMP") : ".", i);
        _mkdir(home);
        char cd[600];
        snprintf(cd, sizeof cd, "%s/cache", home);
        _mkdir(cd);
        setenv("HERMES_HOME", home, 1);
        char *path = mm_get_model_metadata_cache_path();
        json_t *off = spec ? json_obj_get(spec, "mtime_offset") : NULL;
        if (off && off->type == JSON_NUMBER) {
            FILE *f = fopen(path, "wb");
            if (f) { fputs("{}", f); fclose(f); }
            struct utimbuf ut;
            ut.actime = ut.modtime = (time_t)((double)time(NULL) + off->num_val);
            utime(path, &ut);
        }
        double age = 0;
        if (mm_model_metadata_disk_cache_age_seconds(&age)) {
            char buf[64];
            snprintf(buf, sizeof buf, "%ld", (long)(age + 0.5));
            WCUP_VALSTR(buf);
        } else {
            WCUP_VALSTR("NONE");
        }
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        remove(path);
        free(path);
        json_free(spec);
        _rmdir(cd);
        _rmdir(home);
        WCUP_END("_model_metadata_disk_cache_age_seconds");
    }
    return 0;
}
