/* gate: _utc_id
 * Wired harness: calls cub_utc_id (curator_backup_ports.c)
 * with the fixture ISO string (absent -> the twin's fixed
 * datetime as ISO). The previous harness echoed the fixture
 * expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *cub_utc_id(const char *now_iso);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_utc_id");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
        const char *raw_now = (nv && nv->type == JSON_STRING && nv->str_val && nv->str_val[0])
                                  ? nv->str_val : "2026-05-01T13:05:42+00:00";
        /* Python parses then re-emits via isoformat(): a trailing Z
         * becomes +00:00. Mirror that here (the port consumes
         * isoformat-shaped strings). */
        char now_buf[128];
        snprintf(now_buf, sizeof(now_buf), "%s", raw_now);
        size_t nlen = strlen(now_buf);
        if (nlen > 0 && now_buf[nlen - 1] == 'Z') now_buf[nlen - 1] = '\0';
        char *res = cub_utc_id(now_buf);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_utc_id");
    }
    return 0;
}
