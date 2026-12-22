/* POSIX regex shim for MinGW (no regex.h/regcomp in the cross-toolchain).
 * Provides the POSIX regex_t layout (priv + re_nsub) and the regcomp/
 * regexec/regfree implemented in compat/winsock/regex_impl.c. */
#pragma once
#include <stddef.h>
#include <sys/types.h>

typedef struct re_guts { char *pattern; int nsub; int cflags; } re_guts;

typedef struct {
    re_guts *priv;
    const char *start;
    const char *end;
    long re_nsub;
} regex_t;

typedef struct { int rm_so; int rm_eo; } regmatch_t;
typedef int regoff_t;

#define REG_EXTENDED 1
#define REG_NOSUB 4
#define REG_ICASE 2
#define REG_NEWLINE 2
#define REG_ESPACE 12
#define REG_NOMATCH 1

int regcomp(regex_t *, const char *, int);
int regexec(const regex_t *, const char *, size_t, regmatch_t *, int);
void regfree(regex_t *);/* extra POSIX/glibc regex flags used by posix_regex.c */
#ifndef REX_ANCHORED
#define REX_ANCHORED 0x40000000
#endif
#ifndef REX_MATCH_BACKTRACE
#define REX_MATCH_BACKTRACE 0x20000000
#endif
#ifndef REX_PCRE_DOT
#define REX_PCRE_DOT 0x1000
#endif
#ifndef REX_DOTALL
#define REX_DOTALL 0x2000
#endif
