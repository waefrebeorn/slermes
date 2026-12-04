/* Exercise the pcre2 compatibility layer the way the six call sites do: compile with options,
 * match with a start offset, read the ovector, and substitute (global and not).
 *
 * Prints one line per case so the output can be diffed against a reference implementation.
 */
#include <stdio.h>
#include <string.h>

#include "pcre2.h"

static pcre2_code *mk(const char *pat, unsigned opts) {
    int err = 0;
    PCRE2_SIZE off = 0;
    return pcre2_compile((PCRE2_SPTR)pat, PCRE2_ZERO_TERMINATED, opts, &err, &off, NULL);
}

int main(void) {
    struct { const char *pat; unsigned opts; const char *subj; } cases[] = {
        { "[0-9]+",                    0,               "abc 123 def 45" },
        { "^(\\w+)@(\\w+)\\.com$",     0,               "me@here.com" },
        { "error|warning",             PCRE2_CASELESS,  "an ERROR here" },
        { "^line",                     PCRE2_MULTILINE, "one\nline two" },
        { "a.b",                       0,               "a\nb" },
        { "a.b",                       PCRE2_DOTALL,    "a\nb" },
        { "(\\d{3})-(\\d{4})",         0,               "tel 555-1234" },
        { "x*",                        0,               "aaax" },
    };

    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        pcre2_code *re = mk(cases[i].pat, cases[i].opts);
        if (!re) { printf("COMPILE_FAIL %u\n", i); continue; }
        pcre2_match_data *md = pcre2_match_data_create_from_pattern(re, NULL);
        int rc = pcre2_match(re, (PCRE2_SPTR)cases[i].subj, PCRE2_ZERO_TERMINATED, 0, 0, md, NULL);
        if (rc < 0) {
            printf("N\n");
        } else {
            PCRE2_SIZE *ov = pcre2_get_ovector_pointer(md);
            printf("M %d %d %d", (int)ov[0], (int)ov[1], rc);
            if (rc > 1 && ov[2] != PCRE2_UNSET) printf(" g1=%d,%d", (int)ov[2], (int)ov[3]);
            if (rc > 2 && ov[4] != PCRE2_UNSET) printf(" g2=%d,%d", (int)ov[4], (int)ov[5]);
            printf("\n");
        }
        pcre2_match_data_free(md);
        pcre2_code_free(re);
    }

    /* substitution */
    struct { const char *pat; unsigned opts; const char *subj; const char *rep; } subs[] = {
        { "\\d+", 0, "a1 b22 c333", "#" },
        { "\\d+", PCRE2_SUBSTITUTE_GLOBAL, "a1 b22 c333", "<$0>" },
        { "(\\w+)@(\\w+)", PCRE2_SUBSTITUTE_GLOBAL, "me@here and you@there", "$2:$1" },
        { "x", 0, "no match here", "y" },
    };
    for (unsigned i = 0; i < sizeof subs / sizeof subs[0]; i++) {
        pcre2_code *re = mk(subs[i].pat, 0);
        if (!re) { printf("SUB_COMPILE_FAIL\n"); continue; }
        pcre2_match_data *md = pcre2_match_data_create_from_pattern(re, NULL);
        unsigned char out[256];
        PCRE2_SIZE outlen = sizeof out;
        int rc = pcre2_substitute(re, (PCRE2_SPTR)subs[i].subj, PCRE2_ZERO_TERMINATED, 0,
                                  subs[i].opts, md, NULL, (PCRE2_SPTR)subs[i].rep, PCRE2_ZERO_TERMINATED,
                                  out, &outlen);
        printf("S %d [%s]\n", rc, rc >= 0 ? (char *)out : "");
        pcre2_match_data_free(md);
        pcre2_code_free(re);
    }
    return 0;
}
