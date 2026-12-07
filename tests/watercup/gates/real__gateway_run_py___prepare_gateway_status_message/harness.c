/* gate: _prepare_gateway_status_message */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern const char *gw_prepare_status_core(int text_nonempty, int raw_surface, int hidden, int terminal, int noisy, int compression_match, int notices_enabled, int looks_like);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_prepare_gateway_status_message");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *rr = gw_prepare_status_core((json_obj_get(fx, "nonempty") && json_obj_get(fx, "nonempty")->type == JSON_BOOL && json_obj_get(fx, "nonempty")->bool_val ? 1 : 0), (json_obj_get(fx, "raw") && json_obj_get(fx, "raw")->type == JSON_BOOL && json_obj_get(fx, "raw")->bool_val ? 1 : 0), (json_obj_get(fx, "hidden") && json_obj_get(fx, "hidden")->type == JSON_BOOL && json_obj_get(fx, "hidden")->bool_val ? 1 : 0), (json_obj_get(fx, "terminal") && json_obj_get(fx, "terminal")->type == JSON_BOOL && json_obj_get(fx, "terminal")->bool_val ? 1 : 0), (json_obj_get(fx, "noisy") && json_obj_get(fx, "noisy")->type == JSON_BOOL && json_obj_get(fx, "noisy")->bool_val ? 1 : 0), (json_obj_get(fx, "compression") && json_obj_get(fx, "compression")->type == JSON_BOOL && json_obj_get(fx, "compression")->bool_val ? 1 : 0), (json_obj_get(fx, "notices") && json_obj_get(fx, "notices")->type == JSON_BOOL && json_obj_get(fx, "notices")->bool_val ? 1 : 0), (json_obj_get(fx, "looks_like") && json_obj_get(fx, "looks_like")->type == JSON_BOOL && json_obj_get(fx, "looks_like")->bool_val ? 1 : 0));
        char pack[8192];
        if (strcmp(rr, "text") == 0) {
            const char *tx = json_obj_get(fx, "message") && json_obj_get(fx, "message")->type == JSON_STRING ? json_obj_get(fx, "message")->str_val : "";
            while (*tx && isspace((unsigned char)*tx)) tx++;
            char tmp[8192];
            snprintf(tmp, sizeof(tmp), "%s", tx);
            size_t L = strlen(tmp);
            while (L > 0 && isspace((unsigned char)tmp[L - 1])) tmp[--L] = '\0';
            snprintf(pack, sizeof(pack), "%s", tmp);
        } else {
            snprintf(pack, sizeof(pack), "none");
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_prepare_gateway_status_message");
    }
    return 0;
}
