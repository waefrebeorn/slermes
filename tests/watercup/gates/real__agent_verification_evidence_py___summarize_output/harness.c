/* gate: _summarize_output
 * Wired harness: calls verify_summarize_output
 * (verification_evidence.c) with the fixture output string
 * (output_repeat materializes long outputs on both sides;
 * absent/null -> "", like the twin's `or ""`). The previous
 * harness echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *verify_summarize_output(const char *output);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_summarize_output");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *input = NULL;
        const json_t *rep = fx ? json_obj_get(fx, "output_repeat") : NULL;
        if (rep && rep->type == JSON_OBJECT) {
            const json_t *cv = json_obj_get(rep, "char");
            char ch = (cv && cv->type == JSON_STRING && cv->str_val && cv->str_val[0])
                          ? cv->str_val[0] : 'a';
            const json_t *nv = json_obj_get(rep, "count");
            long cnt = (nv && nv->type == JSON_NUMBER) ? (long)nv->num_val : 0;
            if (cnt < 0) cnt = 0;
            if (cnt > 100000) cnt = 100000;
            const json_t *pv = fx ? json_obj_get(fx, "pad") : NULL;
            int pad = pv && pv->type == JSON_BOOL && pv->bool_val;
            size_t cap = (size_t)cnt + (pad ? 4 : 1) + 1;
            input = malloc(cap);
            if (input) {
                size_t o = 0;
                if (pad) { input[o++] = ' '; input[o++] = ' '; }
                for (long k = 0; k < cnt; k++) input[o++] = ch;
                if (pad) { input[o++] = ' '; input[o++] = ' '; }
                input[o] = '\0';
            }
        } else {
            const json_t *ov = fx ? json_obj_get(fx, "output") : NULL;
            const char *os = (ov && ov->type == JSON_STRING && ov->str_val) ? ov->str_val : "";
            size_t ln = strlen(os) + 1;
            input = malloc(ln);
            if (input) memcpy(input, os, ln);
        }
        char *res = verify_summarize_output(input ? input : "");
        WCUP_VALSTR(res ? res : "");
        free(res);
        free(input);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_summarize_output");
    }
    return 0;
}
