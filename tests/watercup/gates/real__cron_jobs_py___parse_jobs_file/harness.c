/* gate: _parse_jobs_file core -- pack "<fallback>|<dump-or-raise>" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
#include <stdbool.h>
extern json_t *cronjobs_parse_jobs_file_core(const char *contents, bool *used_fallback,
                                             const char **err_kind);
static void unescape(char *s) {
    char *r = s, *w = s;
    while (*r) {
        if (r[0] == '\\' && r[1] == 'n') { *w++ = '\n'; r += 2; }
        else if (r[0] == '\\' && r[1] == 't') { *w++ = '\t'; r += 2; }
        else *w++ = *r++;
    }
    *w = '\0';
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_parse_jobs_file");
        char *content = strdup(argv[i]);
        unescape(content);
        bool fb = false;
        const char *kind = NULL;
        json_t *d = cronjobs_parse_jobs_file_core(content, &fb, &kind);
        char pack[8192];
        if (!d) {
            snprintf(pack, sizeof(pack), "raise:%s", kind ? kind : "parse");
        } else {
            char *dump = json_dumps_default(d);
            snprintf(pack, sizeof(pack), "%d|%s", fb ? 1 : 0, dump ? dump : "");
            free(dump);
            json_free(d);
        }
        WCUP_VALSTR(pack);
        free(content);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_parse_jobs_file");
    }
    return 0;
}
