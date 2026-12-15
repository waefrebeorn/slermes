/* gate: approval_mask_quoted_newlines
 * links the REAL C port: src/tools/approval_helpers2.c::apr2_mask_quoted_newlines, which now DELEGATES to
 * src/tools/approval_quoted_newlines.c::appquote_mask_quoted_newlines (the faithful 150-line port with
 * sbuf + scan_backtick_end + scan_dollar_paren_end, subst="q", comments=True).
 * LIVE twin: approval/detection/quoted_newlines.py::_mask_quoted_newlines
 *
 * OBSERVABLE = the returned string. The previous harness carried its OWN `static` copy of the function plus
 * WCUP_BRANCH/WCUP_LOOP_TICK instrumentation, so it measured the copy rather than the port -- and a cup that
 * encodes the C control ladder can only match a Python twin that replicates the same ladder, which it did not.
 * Every fixture mismatched, including the three that never even enter the loop.
 *
 * Fixtures arrive JSON-encoded (a "\n" is two characters in the argv text and a real newline after decoding),
 * so multi-line commands survive the command line.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *apr2_mask_quoted_newlines(const char *command);

/* Decode a JSON string literal; fall back to the raw argument. */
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
    if (argc < 3) { fprintf(stderr, "usage: %s <gate> <json-string-fixture>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("mask_quoted_newlines");
        char *in = fixture_text(argv[i]);
        char *out = apr2_mask_quoted_newlines(in ? in : "");
        WCUP_VALSTR(out ? out : "");
        if (out) free(out);
        free(in);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("mask_quoted_newlines");
    }
    return 0;
}
