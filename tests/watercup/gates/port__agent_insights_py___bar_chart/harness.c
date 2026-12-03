/* gate: port__agent_insights_py___bar_chart
 *
 * WIRED BY HAND. The port's API is not the Python signature: Python takes
 * (values: list[int], max_width=20) and returns a list of strings, while ins_bar_chart
 * takes (const long *, count, max_bar) and returns a JSON array of strings. So the
 * harness parses the fixture's JSON array, derives count, and renders the port's JSON
 * back as Python's list repr ("['██', '', '██']") -- the only shape the twin's
 * str(result) can compare against. The sentinel that used to sit here reported
 * PORT BLIND forever.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *ins_bar_chart(const long *values, long count, long max_bar);

static long parse_longs(const char *s, long *out, long cap) {
    long n = 0;
    if (!s) return 0;
    while (*s && *s != '[') s++;
    if (*s != '[') return 0;
    s++;
    while (*s && *s != ']') {
        while (*s == ' ' || *s == ',') s++;
        if (*s == ']' || !*s) break;
        char *end = NULL;
        long v = strtol(s, &end, 10);
        if (end == s) break;
        if (n < cap) out[n++] = v;
        s = end;
        while (*s == ' ') s++;
        if (*s == ',') s++;
    }
    return n;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _bar_chart <input>...\n", argv[0]); return 2; }
    int n = argc - 2;
    for (int i = 2; i < argc; i++) {
        int idx = i - 2;
        long values[64];
        long count = parse_longs(argv[i], values, 64);
        const char *wtext = argv[2 + (idx + 1) % n];
        long max_bar = strtol(wtext, NULL, 10);
        WCUP_BEGIN("_bar_chart");
        char *json = ins_bar_chart(values, count, max_bar);
        /* "[\"a\",\"b\"]" -> "['a', 'b']" (elements are runs of U+2588 or empty). */
        size_t cap = strlen(json) + 8 * (size_t)count + 8;
        char *repr = (char *)malloc(cap);
        size_t k = 0;
        if (repr) {
            repr[k++] = '[';
            int first = 1;
            for (const char *p = json; *p; p++) {
                if (*p != '"') continue;
                const char *q = p + 1;
                while (*q && *q != '"') q++;
                if (!first) { repr[k++] = ','; repr[k++] = ' '; }
                repr[k++] = '\'';
                memcpy(repr + k, p + 1, (size_t)(q - (p + 1)));
                k += (size_t)(q - (p + 1));
                repr[k++] = '\'';
                first = 0;
                p = q;
            }
            repr[k++] = ']';
            repr[k] = '\0';
        }
        WCUP_VALSTR(repr ? repr : json);
        free(repr);
        free(json);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_bar_chart");
    }
    return 0;
}
