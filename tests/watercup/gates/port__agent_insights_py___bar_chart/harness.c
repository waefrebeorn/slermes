/* gate: port__agent_insights_py___bar_chart
 *
 * WIRED BY HAND, arity-correct. The port's API is not the Python signature:
 * Python takes (values: list[int], max_width=20) and returns a list of strings,
 * while ins_bar_chart takes (const long *, count, max_bar) and returns a JSON
 * array of strings. So the harness parses the fixture into the TWO parameters
 * by NAME and renders the port's JSON back as Python's list repr -- the only
 * shape the twin's str(result) can compare against.
 *
 * Why the fixture is one JSON object per case: TwinBase.call hands a
 * positional-argument function the raw input text and pads the further
 * parameters from NEIGHBOURING fixtures. The previous fixture list was
 * ["[1,2,3]","20","[100,1,50]","20","[]"], so case 1 asked Python for
 * _bar_chart("[100,1,50]") -- a list of characters, not a list of ints -- and
 * read its max_width as strtol("[100,1,50]") = 0. Three of five cases were
 * comparing a question nobody asked. A JSON OBJECT fixture is the documented
 * arity form: both sides pull values/max_width by name.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *ins_bar_chart(const long *values, long count, long max_bar);

static long longs_from(const json_t *arr, long *out, long cap) {
    long n = 0;
    if (!arr || arr->type != JSON_ARRAY) return 0;
    size_t len = json_len(arr);
    for (size_t i = 0; i < len && n < cap; i++) {
        json_t *e = json_get(arr, i);
        if (!e) continue;
        if (e->type == JSON_NUMBER)      out[n++] = (long)e->num_val;
        else if (e->type == JSON_BOOL)   out[n++] = e->bool_val ? 1 : 0;
        else if (e->type == JSON_STRING) out[n++] = (long)strtol(e->str_val, NULL, 10);
        else                             out[n++] = 0;
    }
    return n;
}

/* ["a","b"] -> ['a', 'b'] : Python's repr of a list of strings. Elements are
 * runs of U+2588 or empty, so no quoting/escaping inside an element is needed. */
static char *py_list_repr(const char *json, long count) {
    size_t cap = strlen(json) + 8 * (size_t)(count > 0 ? count : 1) + 8;
    char *repr = (char *)malloc(cap);
    if (!repr) return NULL;
    size_t k = 0;
    repr[k++] = '[';
    int first = 1;
    for (const char *p = json; *p; p++) {
        if (*p != '"') continue;
        const char *q = p + 1;
        while (*q && *q != '"') q++;
        if (!first) { repr[k++] = ','; repr[k++] = ' '; }
        repr[k++] = 0x27;                 /* the quote character */
        size_t n = (size_t)(q - (p + 1));
        memcpy(repr + k, p + 1, n);
        k += n;
        repr[k++] = 0x27;
        first = 0;
        p = q;
    }
    repr[k++] = ']';
    repr[k] = 0;
    return repr;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _bar_chart <json-object>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        long values[64];
        long count = 0;
        long max_bar = 20;
        json_t *obj = json_parse(argv[i], NULL);
        if (obj && obj->type == JSON_OBJECT) {
            count = longs_from(json_obj_get(obj, "values"), values, 64);
            max_bar = (long)json_get_num(obj, "max_width", 20.0);
        }
        WCUP_BEGIN("_bar_chart");
        char *json = ins_bar_chart(values, count, max_bar);
        char *repr = json ? py_list_repr(json, count) : NULL;
        WCUP_VALSTR(repr ? repr : (json ? json : "[]"));
        free(repr);
        free(json);
        if (obj) json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_bar_chart");
    }
    return 0;
}
