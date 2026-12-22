/* gate: agent_iteration_budget consume/refund (wired, KIND baked) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool itb_state_consume(json_t *state);
extern void itb_state_refund(json_t *state);

static void run_one(const char *arg) {
    WCUP_BEGIN("itb_state_ops");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    json_t *state = json_copy(json_obj_get(fx, "state"));
    if (!state) state = json_object();
    char pack[256];
    pack[0] = '\0';
    const json_t *ops = json_obj_get(fx, "ops");
    if (ops && ops->type == JSON_ARRAY) {
        for (size_t i = 0; i < ops->c.count; i++) {
            json_t *op = ops->c.items[i];
            const char *opn = (op && op->type == JSON_STRING) ? op->str_val : "";
            char one[32];
            if (strcmp(opn, "consume") == 0) {
                bool r = itb_state_consume(state);
                snprintf(one, sizeof(one), "%s%s", i ? "," : "", r ? "true" : "false");
            } else if (strcmp(opn, "refund") == 0) {
                itb_state_refund(state);
                snprintf(one, sizeof(one), "%svoid", i ? "," : "");
            } else {
                snprintf(one, sizeof(one), "%sskip", i ? "," : "");
            }
            strncat(pack, one, sizeof(pack) - strlen(pack) - 1);
        }
    }
    const json_t *uv = json_obj_get(state, "used");
    long used = (uv && uv->type == JSON_NUMBER) ? (long)uv->num_val : 0;
    char tail[64];
    snprintf(tail, sizeof(tail), "|%ld", used);
    strncat(pack, tail, sizeof(pack) - strlen(pack) - 1);
    WCUP_VALSTR(pack);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("itb_state_ops");
    json_free(state);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
