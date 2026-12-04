/* regex_cli -- run the in-tree POSIX regex engine over a case file, so it can be compared with a
 * reference implementation instead of trusted.
 *
 * Input: one case per line, tab separated: pattern, subject, flags (any of E I N; E is assumed).
 * Output: one line per case, "M <so> <eo>" for a match at that span or "N" for no match.
 *
 * Exit code is 0 even when a case fails to compile: the failure is data, printed as "E <code>".
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "regex.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: regex_cli <cases.tsv>\n");
        return 2;
    }
    FILE *f = fopen(argv[1], "r");
    if (!f) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 2;
    }

    static char line[8192];
    while (fgets(line, sizeof line, f)) {
        size_t got = strlen(line);
        while (got > 0 && (line[got - 1] == '\n' || line[got - 1] == '\r')) line[--got] = 0;
        if (got == 0) continue;

        char *t1 = strchr(line, '\t');
        if (!t1) { printf("E badline\n"); continue; }
        *t1 = 0;
        char *subject = t1 + 1;
        char *t2 = strchr(subject, '\t');
        const char *flags = "";
        if (t2) { *t2 = 0; flags = t2 + 1; }

        int cflags = REG_EXTENDED;
        for (const char *c = flags; *c; c++) {
            if (*c == 'I') cflags |= REG_ICASE;
            if (*c == 'N') cflags |= REG_NEWLINE;
        }

        regex_t re;
        int rc = regcomp(&re, line, cflags);
        if (rc != 0) { printf("E %d\n", rc); continue; }

        regmatch_t pm[4];
        rc = regexec(&re, subject, 4, pm, 0);
        if (rc == 0) printf("M %d %d\n", (int)pm[0].rm_so, (int)pm[0].rm_eo);
        else printf("N\n");
        regfree(&re);
    }
    fclose(f);
    return 0;
}
