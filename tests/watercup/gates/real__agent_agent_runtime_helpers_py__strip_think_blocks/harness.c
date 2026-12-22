/* gate: strip_think_blocks
 * Wired harness: calls strip_think_blocks (agent_message_sanitize.c).
 * The previous harness echoed the fixture expected field.
 * Content resolution mirrors the twin: falsy/missing -> the
 * default "<think>secret</think>visible" fixture.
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
extern char *strip_think_blocks(const char *text);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("strip_think_blocks");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *cv = fx ? json_obj_get(fx, "content") : NULL;
        const char *content = (cv && cv->type == JSON_STRING && cv->str_val && cv->str_val[0]) ? cv->str_val : "<think>secret</think>visible";
        char *res = strip_think_blocks(content);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("strip_think_blocks");
    }
    return 0;
}
