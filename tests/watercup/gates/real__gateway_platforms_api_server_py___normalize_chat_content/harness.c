/* gate: _normalize_chat_content */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
char *aps_normalize_chat_content(const json_t *content, int depth);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_chat_content");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[16384];
        {
            json_t *content = json_obj_get(fx, "content");
            char *r = aps_normalize_chat_content(content, 0);
            snprintf(pack, sizeof(pack), "%s", r ? r : "null");
            free(r);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_chat_content");
    }
    return 0;
}
