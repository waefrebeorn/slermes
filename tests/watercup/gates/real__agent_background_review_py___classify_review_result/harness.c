/* gate: _classify_review_result
 * Wired harness: calls classify_review_result
 * (background_review_ports.c). The previous harness echoed
 * the fixture expected field. Actions resolution mirrors
 * the twin: absent/empty -> [].
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *classify_review_result(json_t *actions);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_classify_review_result");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *av = fx ? json_obj_get(fx, "actions") : NULL;
        json_t *owned = NULL;
        json_t *actions = av;
        if (!av || av->type != JSON_ARRAY || av->c.count == 0) {
            owned = json_array();
            actions = owned;
        }
        char *res = classify_review_result(actions);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_classify_review_result");
    }
    return 0;
}
