/* gate: _normalize_multimodal_content */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
char *aps_normalize_multimodal_content(const char *content_json);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_normalize_multimodal_content");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[16384];
        {
            char *r = aps_normalize_multimodal_content((json_obj_get(fx, "content_json") && json_obj_get(fx, "content_json")->type == JSON_STRING ? json_obj_get(fx, "content_json")->str_val : NULL));
            if (!r) {
                snprintf(pack, sizeof(pack), "null");
            } else if (strncmp(r, "{\"error\": \"", 11) == 0) {
                const char *msg = r + 11;
                size_t ml = strlen(msg);
                while (ml > 0 && (msg[ml - 1] == '"' || msg[ml - 1] == '}')) ml--;
                char mbuf[4096];
                if (ml >= sizeof(mbuf)) ml = sizeof(mbuf) - 1;
                memcpy(mbuf, msg, ml);
                mbuf[ml] = '\0';
                snprintf(pack, sizeof(pack), "raise:%s", mbuf);
                free(r);
            } else {
                snprintf(pack, sizeof(pack), "%s", r);
                free(r);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_normalize_multimodal_content");
    }
    return 0;
}
