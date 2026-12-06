/* gate: port__hermes_cli_config_py___strip_dotted_keys
 *
 * Fixtures are "CFG_JSON|KEYS_JSON_ARRAY". Pack: dump(mutated cfg) +
 * "|" + dump(sorted stripped) -- LIVE returns a set (hash order), so
 * both sides sort for determinism.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern json_t *config_py_strip_dotted_keys(json_t *cfg, const json_t *dotted_keys, json_t **out_stripped);

static int cmp_str(const void *a, const void *b) {
    const char * const *sa = (const char * const *)a;
    const char * const *sb = (const char * const *)b;
    return strcmp(*sa, *sb);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _strip_dotted_keys <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_dotted_keys");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *cfg_s = bar ? strndup(fix, (size_t)(bar - fix)) : NULL;
        char *err = NULL;
        json_t *cfg = cfg_s ? json_parse(cfg_s, &err) : NULL;
        json_t *keys = bar ? json_parse(bar + 1, &err) : NULL;
        json_t *stripped = NULL;
        json_t *ret = (cfg && keys) ? config_py_strip_dotted_keys(cfg, keys, &stripped) : NULL;
        char *cfg_dump = ret ? json_dumps_default(ret) : NULL;
        char *str_dump = NULL;
        if (stripped && stripped->type == JSON_ARRAY) {
            size_t n = stripped->c.count;
            const char **names = (const char **)calloc(n ? n : 1, sizeof(char *));
            size_t m = 0;
            for (size_t k = 0; k < n; k++) {
                json_t *it = stripped->c.items[k];
                if (it && it->type == JSON_STRING && it->str_val) names[m++] = it->str_val;
            }
            qsort(names, m, sizeof(char *), cmp_str);
            json_t *sorted = json_array();
            for (size_t k = 0; k < m; k++) json_append(sorted, json_string(names[k]));
            str_dump = json_dumps_default(sorted);
            json_free(sorted);
            free(names);
        }
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s|%s", cfg_dump ? cfg_dump : "NULL", str_dump ? str_dump : "NULL");
        WCUP_VALSTR(pack);
        free(cfg_dump); free(str_dump);
        if (stripped) json_free(stripped);
        if (cfg) json_free(cfg);
        if (keys) json_free(keys);
        free(cfg_s); free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_strip_dotted_keys");
    }
    return 0;
}
