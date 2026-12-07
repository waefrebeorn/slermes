/* gate: _is_control_interrupt_message */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern bool gw_is_control_interrupt_message(const char *message);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_control_interrupt_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        int r = gw_is_control_interrupt_message((json_obj_get(fx, "message") && json_obj_get(fx, "message")->type == JSON_STRING ? json_obj_get(fx, "message")->str_val : NULL));
        char pack[16];
        snprintf(pack, sizeof(pack), "%d", r ? 1 : 0);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_control_interrupt_message");
    }
    return 0;
}
