/* gate: extract_reasoning
 * Wired harness: calls extract_reasoning (agent_message_sanitize.c)
 * with the twin's fixed content "ans". The previous harness echoed
 * the fixture expected field. Reasoning resolution mirrors the
 * twin: falsy/missing -> "think1". NULL result renders "None"
 * like the twin str(None).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *extract_reasoning(const char *content, const char *reasoning);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("extract_reasoning");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *rv = fx ? json_obj_get(fx, "reasoning") : NULL;
        const char *reasoning = (rv && rv->type == JSON_STRING && rv->str_val && rv->str_val[0]) ? rv->str_val : "think1";
        char *res = extract_reasoning("ans", reasoning);
        WCUP_VALSTR(res ? res : "None");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("extract_reasoning");
    }
    return 0;
}
