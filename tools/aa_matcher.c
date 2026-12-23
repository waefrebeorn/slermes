/*
 * tools/aa_matcher.c -- self-contained wildcard matcher ('*' and '?') for slermes.
 *
 * build:
 *   source build/winlibs-env.sh
 *   gcc -std=c11 -O2 -Wall -Wextra -o aa_matcher.exe tools/aa_matcher.c
 *
 * usage:
 *   aa_matcher --selftest
 *   aa_matcher <pattern> <text>      exit 0 on match, 1 on no match, 2 on usage error
 *
 * Semantics: '*' matches any run of characters including the empty run, '?' matches
 * exactly one character, every other byte matches itself. Matching is whole-string and
 * byte-oriented; the matcher is iterative (single backtracking point per '*') so it runs
 * in O(len(pattern) * len(text)) worst case with no recursion and no allocation.
 */

#include <stdio.h>
#include <string.h>

static int aa_match(const char *pattern, const char *text)
{
    const char *star_pattern = NULL;
    const char *star_text = NULL;

    while (*text != '\0') {
        if (*pattern == '?' || (*pattern != '\0' && *pattern == *text)) {
            pattern++;
            text++;
        } else if (*pattern == '*') {
            star_pattern = pattern++;
            star_text = text;
        } else if (star_pattern != NULL) {
            pattern = star_pattern + 1;
            text = ++star_text;
        } else {
            return 0;
        }
    }
    while (*pattern == '*')
        pattern++;
    return *pattern == '\0';
}

struct case_ {
    const char *pattern;
    const char *text;
    int want;
};

static int selftest(void)
{
    static const struct case_ cases[] = {
        {"", "", 1},
        {"", "a", 0},
        {"*", "", 1},
        {"*", "anything", 1},
        {"?", "", 0},
        {"?", "a", 1},
        {"?", "ab", 0},
        {"abc", "abc", 1},
        {"abc", "abd", 0},
        {"abc", "abcd", 0},
        {"a*c", "abc", 1},
        {"a*c", "ac", 1},
        {"a*c", "abdc", 1},
        {"a*c", "ab", 0},
        {"*.c", "tools/aa_matcher.c", 1},
        {"*.c", "README.md", 0},
        {"*a*b*", "xaybz", 1},
        {"*a*b*", "xaybzq", 1},
        {"*a*b*", "xbz", 0},
        {"a?c", "abc", 1},
        {"a?c", "ac", 0},
        {"a?c", "abbc", 0},
        {"*?", "a", 1},
        {"*?", "", 0},
        {"**", "abc", 1},
        {"a**b", "ab", 1},
        {"*.*", "archive.tar.gz", 1},
        {"*.*", "noext", 0},
        {"?????", "abcde", 1},
        {"?????", "abcdef", 0},
        {"?*?", "x", 0},
        {"?*?", "xy", 1},
        {"*ab*ab*", "abxxabxxab", 1},
        {"a*b*c", "aXbYbZc", 1},
        {"a*b*c", "aXbYbZ", 0},
        {"*x", "abcx", 1},
        {"*x", "xabc", 0},
        {"x*", "xabc", 1},
        {"x*", "abcx", 0},
        {"\\*", "\\*", 1},
        {"\\*", "a", 0},
    };
    size_t i;
    int ok = 1;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        int got = aa_match(cases[i].pattern, cases[i].text);
        if (got != cases[i].want) {
            fprintf(stderr, "selftest: aa_match(\"%s\", \"%s\") = %d, want %d\n",
                    cases[i].pattern, cases[i].text, got, cases[i].want);
            ok = 0;
        }
    }
    if (!ok) {
        fprintf(stderr, "selftest: FAILED\n");
        return 1;
    }
    puts("OK");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--selftest") == 0)
        return selftest();
    if (argc == 3)
        return aa_match(argv[1], argv[2]) ? 0 : 1;
    fputs("usage: aa_matcher --selftest\n"
          "       aa_matcher <pattern> <text>\n", stderr);
    return 2;
}
