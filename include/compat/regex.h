
#ifndef SLERMES_POSIX_REGEX_COMPAT_H
#define SLERMES_POSIX_REGEX_COMPAT_H

/* slermes carries its own POSIX regular expressions.
 *
 * This header shadows the toolchain's <regex.h>, which on this platform is TRE: every regcomp call
 * in the tree became an import of libtre-5.dll. A shipped binary that needs a regex engine as a
 * separate DLL is one more file that has to be beside it, so the engine lives in lib/libregex/posix_regex.c and these
 * declarations are the whole public surface.
 *
 * Flags keep the POSIX values callers already pass (REG_EXTENDED 1, REG_ICASE 2, REG_NEWLINE 4,
 * REG_NOSUB 8) so no call site had to change.
 */

#include <stddef.h>

typedef struct {
    size_t re_nsub;   /* number of parenthesised subexpressions */
    void  *priv;      /* compiled program */
} regex_t;

typedef int regoff_t;

typedef struct {
    regoff_t rm_so;
    regoff_t rm_eo;
} regmatch_t;

#define REG_EXTENDED 1
#define REG_ICASE    2
#define REG_NEWLINE  4
#define REG_NOSUB    8

/* Private bits the regex layer uses internally (a PCRE-compatible shim needs DOTALL and anchored
 * matching; POSIX has no flags for either). Callers of regcomp never pass these. */
#define REX_DOTALL   16
#define REX_ANCHORED 32
#define REX_PCRE_DOT 64

#define REG_NOTBOL 1
#define REG_NOTEOL 2

#define REG_NOMATCH 1
#define REG_ESPACE 12

int    regcomp(regex_t *re, const char *pattern, int flags);
int    regexec(const regex_t *re, const char *str, size_t nmatch, regmatch_t pmatch[], int eflags);
size_t regerror(int errcode, const regex_t *re, char *buf, size_t size);
void   regfree(regex_t *re);

/* Search starting at  while keeping the whole string as context, so ^ still means the start of
 * the string. Used by the PCRE2-compatible layer, which passes a start offset. */
int    regexec_from(const regex_t *re, const char *str, size_t len, size_t from,
                    size_t nmatch, regmatch_t pmatch[]);

#endif
