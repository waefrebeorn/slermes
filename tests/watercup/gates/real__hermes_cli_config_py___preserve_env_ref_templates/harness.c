/* gate: real__hermes_cli_config_py___preserve_env_ref_templates
 * Fixtures "CUR|RAW|LOADED" JSON triples ("-" = None). Pack dump. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern json_t *config_py_preserve_env_ref_templates(const json_t *current, const json_t *raw, const json_t *loaded_expanded);
static json_t *parse_or_null(const char *s, char **err) {
    if (strcmp(s, "-") == 0) return NULL;
    return json_parse(s, err);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("WC_TVAR", "tval", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_preserve_env_ref_templates");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char *err = NULL;
        json_t *cur = NULL, *raw = NULL, *loaded = NULL, *res = NULL;
        if (b1 && b2) {
            char *cs = strndup(fix, (size_t)(b1 - fix));
            char *rs = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            cur = parse_or_null(cs, &err);
            raw = parse_or_null(rs, &err);
            loaded = parse_or_null(b2 + 1, &err);
            free(cs); free(rs);
        }
        if (cur) res = config_py_preserve_env_ref_templates(cur, raw, loaded);
        char *dump = res ? json_dumps_default(res) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump);
        if (res) json_free(res);
        if (cur) json_free(cur);
        if (raw) json_free(raw);
        if (loaded) json_free(loaded);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_preserve_env_ref_templates");
    }
    return 0;
}
