/* gate: _safe_text (anthropic_message_convert)
 * Wired harness: calls agent_anthropic_adapter_u_safe_text
 * (anthropic_adapter.c). The previous harness echoed the fixture
 * expected field. Text resolution mirrors the twin (falsy -> "");
 * result mirrors the twin [:40] projection.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *agent_anthropic_adapter_u_safe_text(const char *arg);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_safe_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tv = fx ? json_obj_get(fx, "text") : NULL;
        const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
        char *res = agent_anthropic_adapter_u_safe_text(text);
        if (res && strlen(res) > 40) res[40] = 0;
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_safe_text");
    }
    return 0;
}
