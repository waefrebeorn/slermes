/* gate: i18n_t_selection_ladder
 * links the REAL C port: src/agent/i18n.c::i18n_t_lang (embedded 464KB catalog via i18n_data.inc).
 * LIVE twin: agent/i18n.py::t(key, lang="en")
 *
 * OBSERVABLE = the translated string. Explicit lang="en" on both sides so the answer does not depend on
 * getenv/config language resolution (a separate, known divergence: i18n.c reads getenv directly where the
 * reference falls back to config.yaml).
 *
 * What this gate used to be: c_fn "wc_i18n_t" -- a symbol that exists NOWHERE in the tree -- with the harness
 * carrying its own `static` traced copy of resolve_alias/normalize_lang/catalog_lookup/format_string plus a
 * B1..B4 branch ladder, and a twin that had to reproduce that ladder exactly. It measured a copy of a copy
 * against a hand-mirrored ladder, so it could not fail for a behavioural reason. Fixtures were keys like
 * "hello" that are not in any catalog, where both sides just echo the input.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

char *i18n_t_lang(const char *key, const char *lang);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <key>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("t");
        const char *key = strcmp(argv[i], "NULL") == 0 ? "" : argv[i];
        char *out = i18n_t_lang(key, "en");
        WCUP_VALSTR(out ? out : "");
        if (out) free(out);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("t");
    }
    return 0;
}
