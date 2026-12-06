/* gate: real__cron_jobs_py___normalize_workdir
 *
 * Sandbox fixtures: modes mkfile/existing/rel/missing/tilde/file.
 * Pack resolved path ("<CWD>"-normalized) or "raise:<kind>".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <direct.h>
#include "watercup.h"

extern char *cronjobs_normalize_workdir(const char *workdir, char **err);

static void wf(const char *path) {
    FILE *f = fopen(path, "wb");
    if (f) { fputs("x", f); fclose(f); }
}

static const char *setup(const char *mode, char *buf, size_t buf_sz) {
    char cwd[4096];
    if (!_getcwd(cwd, sizeof(cwd))) cwd[0] = '\0';
    if (strcmp(mode, "existing") == 0) { mkdir("realdir", 0755); snprintf(buf, buf_sz, "%s/realdir", cwd); return buf; }
    if (strcmp(mode, "rel") == 0) return "relative/path";
    if (strcmp(mode, "missing") == 0) { snprintf(buf, buf_sz, "%s/no_such_dir_xyz", cwd); return buf; }
    if (strcmp(mode, "file") == 0) { wf("afile.txt"); snprintf(buf, buf_sz, "%s/afile.txt", cwd); return buf; }
    if (strcmp(mode, "tilde") == 0) { mkdir("realdir", 0755); return "~/realdir"; }
    if (strcmp(mode, "empty") == 0) return "";
    return mode;
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_workdir");
        char cwd[4096];
        if (!_getcwd(cwd, sizeof(cwd))) cwd[0] = '\0';
        char modebuf[4096];
        const char *input = setup(argv[i], modebuf, sizeof(modebuf));
        setenv("USERPROFILE", cwd, 1);
        setenv("HOME", cwd, 1);
        char *err = NULL;
        char *r = cronjobs_normalize_workdir(input, &err);
        char pack[8192];
        if (err) {
            const char *kind = strstr(err, "absolute") ? "abs" : (strstr(err, "does not exist") ? "missing" : "notdir");
            snprintf(pack, sizeof(pack), "raise:%s", kind);
        } else if (!r) {
            snprintf(pack, sizeof(pack), "none");
        } else {
            for (char *p = r; *p; p++) if (*p == '\\') *p = '/';
            char cwdn[4096];
            snprintf(cwdn, sizeof(cwdn), "%s", cwd);
            for (char *p = cwdn; *p; p++) if (*p == '\\') *p = '/';
            if (strncmp(r, cwdn, strlen(cwdn)) == 0)
                snprintf(pack, sizeof(pack), "<CWD>%s", r + strlen(cwdn));
            else
                snprintf(pack, sizeof(pack), "%s", r);
        }
        WCUP_VALSTR(pack);
        free(r); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_workdir");
    }
    return 0;
}
