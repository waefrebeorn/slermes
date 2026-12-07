/* gate: _extract_pruned_skill_names */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_extract_pruned_skill_names");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[2048];
        pack[0] = '\0';
        {
            const char *text = (json_obj_get(fx, "text") && json_obj_get(fx, "text")->type == JSON_STRING ? json_obj_get(fx, "text")->str_val : NULL);
            if (text) {
                const char *prefix = "[SKILL_PRUNED:";
                const char *needle = "reload with skill_view(name='";
                size_t nl = strlen(needle);
                const char *p = text;
                while ((p = strstr(p, prefix)) != NULL) {
                    const char *close = strchr(p, ']');
                    const char *hit = NULL;
                    if (close) {
                        const char *q = p;
                        while (q < close) {
                            const char *f = strstr(q, needle);
                            if (!f || f > close) break;
                            hit = f;
                            break;
                        }
                    }
                    if (hit) {
                        const char *ns = hit + nl;
                        const char *ne = strchr(ns, '\'');
                        if (ne && ne < close && ne > ns) {
                            char namebuf[256];
                            size_t cl = ne - ns;
                            if (cl >= sizeof(namebuf)) cl = sizeof(namebuf) - 1;
                            memcpy(namebuf, ns, cl);
                            namebuf[cl] = '\0';
                            int dup = 0;
                            /* dedupe via pack scan on segment boundaries */
                            {
                                const char *scan = pack;
                                while (scan && *scan) {
                                    if (strncmp(scan, namebuf, strlen(namebuf)) == 0 && (scan[strlen(namebuf)] == ',' || scan[strlen(namebuf)] == '\0')) dup = 1;
                                    const char *cm = strchr(scan, ',');
                                    scan = cm ? cm + 1 : NULL;
                                }
                            }
                            if (!dup) {
                                if (*pack) strncat(pack, ",", sizeof(pack) - strlen(pack) - 1);
                                strncat(pack, namebuf, sizeof(pack) - strlen(pack) - 1);
                            }
                        }
                    }
                    p = p + 1;
                }
            }
            if (!*pack) snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_extract_pruned_skill_names");
    }
    return 0;
}
