/* gate: platforms_helpers_split_markdown_atoms
 * links the REAL C port: src/gateway/platforms/platforms_helpers_md.c::helpers_md_split_markdown_atoms
 * LIVE twin: gateway/platforms/helpers.py::split_markdown_atoms
 *
 * OBSERVABLE = the returned atom list as a JSON array.
 *
 * What this gate used to be: c_fn "wc_split_markdown_atoms" -- a symbol that exists NOWHERE in the tree -- with
 * the harness carrying its own traced copy, and the corpus hello/world/''/test123/NULL: five strings with no
 * fences, no tables, no blank lines and no paragraphs to split, so the three atom kinds the function exists to
 * separate were never produced.
 *
 * Fixtures arrive JSON-encoded so real newlines survive the command line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char **helpers_md_split_markdown_atoms(const char *text);
char *json_dumps_default(const json_t *n);
void json_free(json_t *n);

static char *fixture_text(const char *arg) {
    if (arg && arg[0] == '"') {
        json_t *n = json_parse(arg, NULL);
        if (n && n->type == JSON_STRING && n->str_val) {
            char *out = strdup(n->str_val);
            json_free(n);
            if (out) return out;
        }
        if (n) json_free(n);
    }
    return strdup(arg ? arg : "");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <json-string>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("split_markdown_atoms");
        char *in = fixture_text(argv[i]);
        char **atoms = helpers_md_split_markdown_atoms(in ? in : "");
        json_t *arr = json_array();
        for (int k = 0; atoms && atoms[k]; k++)
            json_append(arr, json_string(atoms[k]));
        char *js = json_dumps_default(arr);
        WCUP_VALSTR(js ? js : "[]");
        if (js) free(js);
        json_free(arr);
        if (atoms) for (int k = 0; atoms[k]; k++) free(atoms[k]);
        free(atoms);
        free(in);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("split_markdown_atoms");
    }
    return 0;
}
