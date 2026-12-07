/* gate: _prepare_resume_pending_message */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_prepare_resume_core(int message_nonempty_str, const char *message, const char *recovery, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_prepare_resume_pending_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pr[8192];
        json_t *mv = fx ? json_obj_get(fx, "message") : NULL;
        int nonempty = 0;
        const char *ms = NULL;
        if (mv && mv->type == JSON_STRING && mv->str_val) {
            ms = mv->str_val;
            for (const char *q = ms; *q; q++)
                if (!isspace((unsigned char)*q)) nonempty = 1;
        }
        gw_prepare_resume_core(nonempty, ms,
            json_obj_get(fx, "recovery") && json_obj_get(fx, "recovery")->type == JSON_STRING ? json_obj_get(fx, "recovery")->str_val : "",
            pr, sizeof(pr));
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", pr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prepare_resume_pending_message");
    }
    return 0;
}
