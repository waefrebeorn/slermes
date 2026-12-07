/* gate: _mint_prompt */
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
        WCUP_BEGIN("_mint_prompt");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[1024];
        {
            const char *nonce = (json_obj_get(fx, "nonce") && json_obj_get(fx, "nonce")->type == JSON_STRING ? json_obj_get(fx, "nonce")->str_val : NULL);
            const char *hexv = (json_obj_get(fx, "token_hex") && json_obj_get(fx, "token_hex")->type == JSON_STRING ? json_obj_get(fx, "token_hex")->str_val : NULL);
            double now = (json_obj_get(fx, "now") && json_obj_get(fx, "now")->type == JSON_NUMBER ? json_obj_get(fx, "now")->num_val : 0.0);
            double timeout = (json_obj_get(fx, "timeout_s") && json_obj_get(fx, "timeout_s")->type == JSON_NUMBER ? json_obj_get(fx, "timeout_s")->num_val : 0.0);
            json_t *pending = json_obj_get(fx, "pending");
            long long remaining = 0;
            if (pending && pending->type == JSON_OBJECT)
                for (size_t i = 0; i < pending->c.count; i++) {
                    json_t *st = pending->c.items[i];
                    double exp = 0;
                    if (st && st->type == JSON_OBJECT) {
                        json_t *ev = json_obj_get(st, "expires_at");
                        if (ev && ev->type == JSON_NUMBER) exp = ev->num_val;
                    }
                    if (!(exp < now)) remaining++;
                }
            remaining++;
            snprintf(pack, sizeof(pack), "%s.%s|%g|%lld", nonce ? nonce : "", hexv ? hexv : "", now + timeout, remaining);
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_mint_prompt");
    }
    return 0;
}
