/* gate: _msg_text
 * Wired harness: calls msg_text (background_review.c). The
 * previous harness echoed the fixture expected field.
 * Message resolution mirrors the twin: absent/empty msg ->
 * the twin default {"content":" hi "} fixture.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern const char *msg_text(const json_t *m);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_msg_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *mv = fx ? json_obj_get(fx, "msg") : NULL;
        json_t *owned = NULL;
        json_t *msg = mv;
        if (!mv || mv->type != JSON_OBJECT || mv->c.count == 0) {
            owned = json_parse("{\"content\":\" hi \"}", NULL);
            msg = owned;
        }
        const char *res = msg_text(msg);
        WCUP_VALSTR(res ? res : "");
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_msg_text");
    }
    return 0;
}
