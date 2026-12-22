/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern int cronjobs_parse_duration(const char *s);
static void run_one(const char *arg) {
    WCUP_BEGIN("cronjobs_parse_duration");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *svv = fx ? json_obj_get(fx, "s") : NULL;
    const char *s = (svv && svv->type == JSON_STRING) ? svv->str_val : NULL;
    int r = cronjobs_parse_duration(s);
    char buf[512];
    if (r < 0) {
        /* Python message uses stripped+lowered s */
        char low[256];
        size_t pos = 0;
        const char *q = s ? s : "";
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t n = strlen(q);
        while (n > 0 && (q[n-1] == ' ' || q[n-1] == '\t' || q[n-1] == '\n' || q[n-1] == '\r')) n--;
        for (size_t i = 0; i < n && pos + 1 < sizeof(low); i++) {
            unsigned char c = (unsigned char)q[i];
            low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
        }
        low[pos] = '\0';
        snprintf(buf, sizeof(buf),
                 "exc:ValueError:Invalid duration: '%s'. Use format like '30m', '2h', '1d', or a bare unit like 'hour' (defaults to 1).",
                 low);
    } else {
        snprintf(buf, sizeof(buf), "%d", r);
    }
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cronjobs_parse_duration");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
