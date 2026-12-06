/* gate: cache_ttl_means_disabled
 *
 * The C entry takes the Python value's SHAPE explicitly: (ttl_str, is_bool, bool_val). A gate that passes
 * only a string cannot express None / False / True, which are three of the five disable synonyms, so the
 * fixtures decode a tagged value and hand each side the same semantic input.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern bool cache_ttl_means_disabled(const char *ttl_str, bool is_bool, bool bool_val);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        json_t *fx = json_parse(argv[i], NULL);
        if (!fx) { fprintf(stderr, "bad fixture\n"); return 2; }
        json_t *jk = json_obj_get(fx, "kind"), *jv = json_obj_get(fx, "value");
        const char *kind = (jk && jk->str_val) ? jk->str_val : "str";
        const char *sval = (jv && jv->str_val) ? jv->str_val : NULL;
        bool is_bool = false, bool_val = false;
        if (!strcmp(kind, "none")) sval = NULL;
        else if (!strcmp(kind, "false")) { is_bool = true; bool_val = false; }
        else if (!strcmp(kind, "true")) { is_bool = true; bool_val = true; }
        else if (!strcmp(kind, "int")) sval = "300";      /* unknown type: not a disable synonym */
        WCUP_BEGIN("cache_ttl_means_disabled");
        bool res = cache_ttl_means_disabled(sval, is_bool, bool_val);
        WCUP_VALSTR(res ? "1" : "0");
        json_free(fx);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("cache_ttl_means_disabled");
    }
    return 0;
}
