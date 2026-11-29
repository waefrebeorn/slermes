/* Port gate harness for hermes_cli/setup_summary.py (gate w10_setupsumma_2652f3). */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "noc_w10_setupsumma_2652f3.h"

static void emit_key(const char *key, json_t *v) {
    char *s = v ? json_dumps(v, 0) : NULL;
    printf("\"%s\":", key);
    if (s) { fputs(s, stdout); free(s); }
    else fputs("null", stdout);
}
int main(void) {
    char line[32768];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        const char *func = json_get_str(in, "func", "");
        json_t *out = NULL;
        if(!strcmp(func,"managed_or_provider_row")) out=w10_setupsumma_2652f3_managed_or_provider_row(
            json_get_str(in,"name",""),json_get_str(in,"managed_label",""),json_get_str(in,"missing_hint",""),json_obj_get(in,"feature"));
        else if(!strcmp(func,"web_row")) out=w10_setupsumma_2652f3_web_row(json_obj_get(in,"feature"));
        else if(!strcmp(func,"browser_row")) out=w10_setupsumma_2652f3_browser_row(json_obj_get(in,"feature"));
        else if(!strcmp(func,"image_gen_row")) out=w10_setupsumma_2652f3_image_gen_row(json_obj_get(in,"feature"),json_get_str(in,"backend",""));
        else if(!strcmp(func,"video_gen_row")) out=w10_setupsumma_2652f3_video_gen_row(json_obj_get(in,"feature"),json_get_str(in,"backend",""));
        else if(!strcmp(func,"always_on_rows")) out=w10_setupsumma_2652f3_always_on_rows();
        else out=json_string("UNKNOWN_FUNC");
        printf("{");
        emit_key("func", json_string(func));
        fputs(",", stdout);
        emit_key("out", out);
        for (size_t i = 0; i < json_object_size(in); i++) {
            const char *k = json_object_get_key_at(in, i);
            if (!k || !strcmp(k, "func") || !strcmp(k, "out")) continue;
            fputs(",", stdout);
            emit_key(k, json_copy(json_object_get_at(in, i)));
        }
        fputs("}\n", stdout);
        fflush(stdout);
        json_free(out);
        json_free(in);
    }
    return 0;
}
