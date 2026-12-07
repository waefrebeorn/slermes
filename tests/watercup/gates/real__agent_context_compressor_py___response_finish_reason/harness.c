/* gate: _response_finish_reason */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_response_finish_reason");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[512];
        pack[0] = '\0';
        {
            json_t *resp = json_obj_get(fx, "response");
            const char *reason = NULL;
            char rbuf[256] = "";
            if (resp && resp->type == JSON_OBJECT) {
                json_t *choices = json_obj_get(resp, "choices");
                if (choices && choices->type == JSON_ARRAY && choices->c.count > 0) {
                    json_t *first = choices->c.items[0];
                    if (first && first->type == JSON_OBJECT) {
                        json_t *fv = json_obj_get(first, "finish_reason");
                        if (fv && fv->type == JSON_STRING) reason = fv->str_val;
                    }
                }
            }
            if (reason && *reason) {
                size_t w = 0;
                const char *s = reason;
                while (*s && isspace((unsigned char)*s)) s++;
                for (size_t i = 0; s[i] && w < sizeof(rbuf) - 1; i++) {
                    unsigned char c = (unsigned char)s[i];
                    rbuf[w++] = (char)tolower(c);
                }
                while (w > 0 && isspace((unsigned char)rbuf[w - 1])) rbuf[--w] = '\0';
                snprintf(pack, sizeof(pack), "%s", rbuf);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_response_finish_reason");
    }
    return 0;
}
