/* gate: real__agent_secret_sources_onepassword_py___refs_fingerprint
 * links the REAL C port: src/agent/secret_sources_helpers.c::op_refs_fingerprint
 * LIVE twin: agent/secret_sources/onepassword.py::_refs_fingerprint
 *
 * The reference takes a DICT (references: dict[str, str]) and hashes
 *   "\n".join(f"{name}={references[name]}" for name in sorted(references))
 * The C takes the material as TAB-separated "name=reference" pairs, so the harness converts the JSON-object
 * fixture into that form. The old harness passed the raw JSON text, and the twin passed a STRING where the
 * reference expects a dict -- sorted(str) / references[name] raised, so every Python cup was the same ERROR.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *op_refs_fingerprint(const char *x);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_refs_fingerprint");
        json_t *obj = json_parse(argv[i], NULL);
        char *mat = NULL;
        size_t cap = 0, len = 0;
        if (obj && obj->type == JSON_OBJECT) {
            for (size_t k = 0; k < obj->c.count; k++) {
                json_t *v = obj->c.items[k];
                const char *key = obj->c.keys[k];
                const char *val = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
                size_t need = len + strlen(key) + strlen(val) + 3;
                if (need > cap) { cap = need * 2 + 64; mat = (char *)realloc(mat, cap); }
                if (!mat) break;
                if (len) mat[len++] = '\t';
                strcpy(mat + len, key); len += strlen(key);
                mat[len++] = '=';
                strcpy(mat + len, val); len += strlen(val);
                mat[len] = '\0';
            }
        }
        if (!mat) mat = strdup("");
        if (obj) json_free(obj);
        char *r = op_refs_fingerprint(mat);
        WCUP_VALSTR(r ? r : "");
        free(r); free(mat);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        fputs(cup, stdout);
        fputc(10, stdout);
        WCUP_END("_refs_fingerprint");
    }
    return 0;
}
