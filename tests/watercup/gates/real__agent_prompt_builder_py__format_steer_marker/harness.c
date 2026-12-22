/* gate: format_steer_marker
 * Wired harness: calls format_steer_marker (src/agent/prompt_builder.c)
 * and renders the twin projection "lines:<n>|<hello-in-result>".
 * The previous harness echoed the fixture expected field.
 * Steer text resolution mirrors the twin: falsy/missing -> "hello".
 * Line count follows Python str.splitlines() on "\\n" boundaries
 * (trailing newline does not add a line); fixtures avoid \\r.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *format_steer_marker(const char *steer_text);

static int wc_lines(const char *s) {
    if (!s || !*s) return 0;
    int lines = 1;
    size_t n = strlen(s);
    for (size_t i = 0; i < n; i++) if (s[i] == 10) lines++;
    if (s[n - 1] == 10) lines--;
    return lines;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("format_steer_marker");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *sv = fx ? json_obj_get(fx, "steer_text") : NULL;
        const char *text = (sv && sv->type == JSON_STRING && sv->str_val && sv->str_val[0]) ? sv->str_val : "hello";
        char *res = format_steer_marker(text);
        char pack[64];
        snprintf(pack, sizeof pack, "lines:%d|%s", wc_lines(res), (res && strstr(res, "hello")) ? "True" : "False");
        WCUP_VALSTR(pack);
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("format_steer_marker");
    }
    return 0;
}
