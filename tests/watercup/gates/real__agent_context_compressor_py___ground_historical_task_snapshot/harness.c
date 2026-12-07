/* gate: _ground_historical_task_snapshot */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);static void gw_strip_into(const char *s, char *buf, size_t n) {
    buf[0] = '\0';
    if (!s) return;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) len--;
    if (len >= n) len = n - 1;
    memcpy(buf, s, len);
    buf[len] = '\0';
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_ground_historical_task_snapshot");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        {
            const char *summary = (json_obj_get(fx, "summary") && json_obj_get(fx, "summary")->type == JSON_STRING ? json_obj_get(fx, "summary")->str_val : NULL);
            const char *snapshot = (json_obj_get(fx, "snapshot") && json_obj_get(fx, "snapshot")->type == JSON_STRING ? json_obj_get(fx, "snapshot")->str_val : NULL);
            char body[8192];
            gw_strip_into(summary, body, sizeof(body));
            char replacement[4096];
            snprintf(replacement, sizeof(replacement), "## Historical Task Snapshot\n%s\n\n", snapshot ? snapshot : "");
            if (!snapshot || !*snapshot) {
                snprintf(pack, sizeof(pack), "%s", summary ? summary : "");
            } else {
                const char *hit = strstr(body, "## Historical Task Snapshot");
                if (!hit) {
                    char joined[8192];
                    snprintf(joined, sizeof(joined), "%s%s", replacement, body);
                    gw_strip_into(joined, pack, sizeof(pack));
                } else {
                    const char *tail = hit + strlen("## Historical Task Snapshot");
                    const char *next = strstr(tail, "\n## ");
                    char out[8192];
                    size_t pre = (size_t)(hit - body);
                    memcpy(out, body, pre);
                    out[pre] = '\0';
                    strncat(out, replacement, sizeof(out) - strlen(out) - 1);
                    if (next) strncat(out, next + 1, sizeof(out) - strlen(out) - 1);
                    gw_strip_into(out, pack, sizeof(pack));
                }
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_ground_historical_task_snapshot");
    }
    return 0;
}
