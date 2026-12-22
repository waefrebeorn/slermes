/* gate: _assistant_content_as_text
 * Wired harness: calls cli_assistant_content_as_text
 * (hermes_cli/cli.c) with the fixture content node (absent ->
 * NULL, Python None). The previous harness echoed the fixture
 * expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *cli_assistant_content_as_text(const json_t *content);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_assistant_content_as_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *res = cli_assistant_content_as_text(fx ? json_obj_get(fx, "content") : NULL);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_assistant_content_as_text");
    }
    return 0;
}
