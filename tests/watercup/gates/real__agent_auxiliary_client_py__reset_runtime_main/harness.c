/* gate: reset_runtime_main */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void aux__set_runtime_main_ctx(const char *provider, const char *model, const char *base_url, const char *api_key, const char *api_mode, const char *auth_mode);
extern void aux__reset_runtime_main(json_t *token);
extern json_t *aux__scoped_runtime_main(const json_t *main_runtime);
extern char *aux__runtime_main_value(const char *field);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("reset_runtime_main");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *tok = aux__scoped_runtime_main(NULL);
        aux__set_runtime_main_ctx("openai", "gpt-4o", "", "", "", "");
        aux__reset_runtime_main(tok);
        char *rr = aux__runtime_main_value("provider");
        char pack[128];
        snprintf(pack, sizeof(pack), "%s", rr ? rr : "");
        free(rr);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("reset_runtime_main");
    }
    return 0;
}
