/* gate: _ensure_cron_dir core -- fixtures {"path": rel, "pre": 0/1} pack exists/raise */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include <sys/stat.h>
#include "watercup.h"
#include "json.h"
extern int cronjobs_ensure_cron_dir_core(const char *path);
static int exists(const char *p) { struct stat st; return stat(p, &st) == 0 ? 1 : 0; }
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ensure_cron_dir");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *pv = fx ? json_obj_get(fx, "path") : NULL;
        json_t *prev = fx ? json_obj_get(fx, "pre") : NULL;
        const char *path = pv && pv->type == JSON_STRING ? pv->str_val : "";
        char deep[4096];
        snprintf(deep, sizeof(deep), "ensure_%d", i);
        /* pre-create parent chain when requested */
        if (prev && prev->type == JSON_BOOL && prev->bool_val) {
            char par[4096];
            snprintf(par, sizeof(par), "%s", path);
            char *slash = strrchr(par, '/');
            if (slash) {
                *slash = '\0';
                char acc[4096];
                acc[0] = '\0';
                for (char *q = par; ; q++) {
                    if (*q == '/' || *q == '\\' || *q == '\0') {
                        char saved = *q;
                        *q = '\0';
                        if (acc[0]) mkdir(acc, 0755);
                        snprintf(acc, sizeof(acc), "%s%s", acc, par[0] ? "" : "");
                        /* simpler: rebuild prefix incrementally below */
                        *q = saved;
                        if (!saved) break;
                    }
                }
                /* fallthrough: mkdir_p equivalent via _mkdir prefixes */
                { char acc2[4096]; acc2[0] = '\0';
                  const char *src = par;
                  while (*src) {
                      const char *nx = strchr(src, '/');
                      size_t seglen = nx ? (size_t)(nx - src) : strlen(src);
                      if (acc2[0]) strncat(acc2, "/", sizeof(acc2) - strlen(acc2) - 1);
                      strncat(acc2, src, seglen);
                      if (seglen) mkdir(acc2, 0755);
                      if (!nx) break;
                      src = nx + 1;
                  } }
            }
        }
        int rc = cronjobs_ensure_cron_dir_core(path);
        char pack[64];
        if (rc != 0) snprintf(pack, sizeof(pack), "raise");
        else snprintf(pack, sizeof(pack), "%d", exists(path));
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ensure_cron_dir");
    }
    return 0;
}
