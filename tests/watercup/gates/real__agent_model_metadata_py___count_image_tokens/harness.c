/* gate: real__agent_model_metadata_py___count_image_tokens
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/model_metadata_ports.c::mmd_count_image_tokens.
 *
 * Python counts image-like PARTS (content, _anthropic_content_blocks, the
 * _multimodal nested content, and output) then multiplies by cost_per_image.
 * The old port strstr'd "image_url" and returned an invented 85+170*n heuristic.
 *
 * Fixture: one JSON object per case with the two named args -- {"msg": {...},
 * "cost_per_image": N}. The harness parses it with libjson and re-serialises
 * msg, so a nested string that merely CONTAINS "image_url" cannot fool it.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern long mmd_count_image_tokens(const char *msg_json, long cost_per_image);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _count_image_tokens <{\"msg\":...,\"cost_per_image\":N}>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_count_image_tokens");
        json_t *case_obj = json_parse(argv[i], NULL);
        long r = 0;
        if (case_obj && case_obj->type == JSON_OBJECT) {
            json_t *msg = json_obj_get(case_obj, "msg");
            char *msg_txt = msg ? json_serialize(msg) : NULL;
            long cost = (long)json_get_num(case_obj, "cost_per_image", 0.0);
            r = mmd_count_image_tokens(msg_txt ? msg_txt : "{}", cost);
            free(msg_txt);
        }
        if (case_obj) json_free(case_obj);
        char out[32];
        snprintf(out, sizeof out, "%ld", r);
        WCUP_VALSTR(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_count_image_tokens");
    }
    return 0;
}
