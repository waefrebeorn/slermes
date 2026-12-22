/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern int console_engine_contains_shell_syntax(const char *line, const char *tokens_csv);
static void run_one(const char *arg) {
    WCUP_BEGIN("console_engine_contains_shell_syntax");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *lv = fx ? json_obj_get(fx, "line") : NULL;
    const char *line = (lv && lv->type == JSON_STRING && lv->str_val) ? lv->str_val : "";
    char csv[512];
    csv[0] = '\0';
    const json_t *tv = fx ? json_obj_get(fx, "tokens") : NULL;
    if (tv && tv->type == JSON_ARRAY) {
        for (size_t i = 0; i < tv->c.count; i++) {
            const json_t *t = tv->c.items[i];
            const char *ts = (t && t->type == JSON_STRING && t->str_val) ? t->str_val : "";
            strcat(csv, i ? "," : "");
            strcat(csv, ts);
        }
    }
    int r = console_engine_contains_shell_syntax(line, csv);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("console_engine_contains_shell_syntax");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
