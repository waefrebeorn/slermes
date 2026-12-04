/* PCRE2-compatible entry points implemented over slermes' own regex engine.
 *
 * Everything here exists so six call sites keep their PCRE2 spelling while the shipped binary stops
 * importing libpcre2-8-0.dll. The engine does the work; this file maps names, flags, offsets and
 * return codes.
 *
 * Return-code contract, as PCRE2 documents it: pcre2_match returns the number of ovector pairs that
 * were set (0 means the ovector was too small, which cannot happen here because it is sized from the
 * pattern), or a negative PCRE2_ERROR_* code.
 */

#include "pcre2.h"

#include <stdlib.h>
#include <string.h>

#include "regex.h"

struct pcre2_real_code_8 {
    regex_t re;
    int nsub;
};

struct pcre2_real_match_data_8 {
    PCRE2_SIZE *ovector;
    size_t npairs;
};

struct pcre2_real_match_context_8 { int unused; };
struct pcre2_real_compile_context_8 { int unused; };

static char *dup_pattern(const unsigned char *pattern, PCRE2_SIZE length) {
    if (!pattern) return NULL;
    size_t n = (length == PCRE2_ZERO_TERMINATED) ? strlen((const char *)pattern) : (size_t)length;
    char *copy = malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, pattern, n);
    copy[n] = 0;
    return copy;
}

pcre2_code_8 *pcre2_compile_8(PCRE2_SPTR8 pattern, PCRE2_SIZE length, uint32_t options,
                              int *errorcode, PCRE2_SIZE *erroroffset,
                              pcre2_compile_context *ccontext) {
    (void)ccontext;
    if (errorcode) *errorcode = 0;
    if (erroroffset) *erroroffset = 0;

    char *pat = dup_pattern(pattern, length);
    if (!pat) {
        if (errorcode) *errorcode = 121;   /* out of memory, PCRE2_ERROR_NOMEMORY family */
        return NULL;
    }

    int flags = REG_EXTENDED | REX_PCRE_DOT;
    if (options & PCRE2_CASELESS) flags |= REG_ICASE;
    if (options & PCRE2_MULTILINE) flags |= REG_NEWLINE;
    if (options & PCRE2_DOTALL) flags |= REX_DOTALL;
    if (options & PCRE2_ANCHORED) flags |= REX_ANCHORED;

    pcre2_code_8 *code = calloc(1, sizeof *code);
    if (!code) {
        free(pat);
        if (errorcode) *errorcode = 121;
        return NULL;
    }

    int rc = regcomp(&code->re, pat, flags);
    free(pat);
    if (rc != 0) {
        if (errorcode) *errorcode = 100 + rc;
        free(code);
        return NULL;
    }
    code->nsub = (int)code->re.re_nsub;
    return code;
}

void pcre2_code_free_8(pcre2_code_8 *code) {
    if (!code) return;
    regfree(&code->re);
    free(code);
}

int pcre2_get_error_message_8(int errorcode, PCRE2_UCHAR *buffer, PCRE2_SIZE bufflen) {
    const char *msg = "pcre2 error";
    switch (errorcode) {
    case 0: msg = "no error"; break;
    case 100 + 2: msg = "quantifier without atom"; break;
    case 100 + 4: msg = "unmatched bracket or parenthesis"; break;
    case 100 + REG_ESPACE: msg = "pattern too large"; break;
    default: break;
    }
    if (!buffer || bufflen == 0) return (int)strlen(msg);
    size_t n = strlen(msg);
    size_t copy = (n < bufflen - 1) ? n : bufflen - 1;
    memcpy(buffer, msg, copy);
    buffer[copy] = 0;
    return (int)copy;
}

pcre2_match_data_8 *pcre2_match_data_create_from_pattern_8(const pcre2_code_8 *code,
                                                           pcre2_match_context *mcontext) {
    (void)mcontext;
    int pairs = code ? code->nsub + 1 : 1;
    if (pairs < 1) pairs = 1;
    if (pairs > 64) pairs = 64;

    pcre2_match_data_8 *md = calloc(1, sizeof *md);
    if (!md) return NULL;
    md->ovector = calloc((size_t)pairs * 2, sizeof(PCRE2_SIZE));
    if (!md->ovector) {
        free(md);
        return NULL;
    }
    md->npairs = (size_t)pairs;
    for (size_t i = 0; i < md->npairs * 2; i++) md->ovector[i] = PCRE2_UNSET;
    return md;
}

void pcre2_match_data_free_8(pcre2_match_data_8 *match_data) {
    if (!match_data) return;
    free(match_data->ovector);
    free(match_data);
}

PCRE2_SIZE *pcre2_get_ovector_pointer_8(pcre2_match_data_8 *match_data) {
    return match_data ? match_data->ovector : NULL;
}

int pcre2_match_8(const pcre2_code_8 *code, PCRE2_SPTR8 subject, PCRE2_SIZE length,
                  PCRE2_SIZE startoffset, uint32_t options, pcre2_match_data_8 *match_data,
                  pcre2_match_context *mcontext) {
    (void)mcontext;
    if (!code || !subject) return PCRE2_ERROR_NOMATCH;

    size_t slen = (length == PCRE2_ZERO_TERMINATED) ? strlen((const char *)subject) : (size_t)length;
    size_t from = (startoffset == PCRE2_ZERO_TERMINATED) ? 0 : (size_t)startoffset;
    if (from > slen) return PCRE2_ERROR_NOMATCH;

    int pairs = code->nsub + 1;
    if (pairs > 64) pairs = 64;

    regmatch_t local[64];
    regmatch_t *pm = local;
    if (match_data && match_data->ovector && (int)match_data->npairs < pairs) pairs = (int)match_data->npairs;

    if (regexec_from(&code->re, (const char *)subject, slen, from, (size_t)pairs, pm) != 0)
        return PCRE2_ERROR_NOMATCH;

    /* PCRE2 does not take PCRE2_ANCHORED at match time if it was given at compile time; treat the
     * match-time option the same way. */
    (void)options;

    if (match_data && match_data->ovector) {
        int used = 1;
        for (int g = 0; g < pairs; g++) {
            if (pm[g].rm_so < 0) {
                match_data->ovector[2 * g] = PCRE2_UNSET;
                match_data->ovector[2 * g + 1] = PCRE2_UNSET;
            } else {
                match_data->ovector[2 * g] = (PCRE2_SIZE)pm[g].rm_so;
                match_data->ovector[2 * g + 1] = (PCRE2_SIZE)pm[g].rm_eo;
                used = g + 1;
            }
        }
        return used;
    }
    return 1;
}

static size_t append_bytes(char *out, size_t pos, size_t cap, const char *src, size_t n) {
    if (out && pos + n < cap) {
        memcpy(out + pos, src, n);
    }
    return pos + n;
}

int pcre2_substitute_8(const pcre2_code_8 *code, PCRE2_SPTR8 subject, PCRE2_SIZE length,
                       PCRE2_SIZE startoffset, uint32_t options, pcre2_match_data_8 *match_data,
                       pcre2_match_context *mcontext, PCRE2_SPTR8 replacement, PCRE2_SIZE rlength,
                       PCRE2_UCHAR *outputbuffer, PCRE2_SIZE *outlengthptr) {
    if (!code || !subject || !replacement || !outlengthptr) return PCRE2_ERROR_NOMATCH;

    size_t slen = (length == PCRE2_ZERO_TERMINATED) ? strlen((const char *)subject) : (size_t)length;
    size_t rlen = (rlength == PCRE2_ZERO_TERMINATED) ? strlen((const char *)replacement) : (size_t)rlength;
    size_t cap = *outlengthptr;
    size_t out = 0;
    size_t copied_until = 0;
    size_t at = (startoffset == PCRE2_ZERO_TERMINATED) ? 0 : (size_t)startoffset;
    int subs = 0;
    int global = (options & PCRE2_SUBSTITUTE_GLOBAL) ? 1 : 0;

    int pairs = code->nsub + 1;
    if (pairs > 64) pairs = 64;

    pcre2_match_data_8 scratch;
    PCRE2_SIZE ovec[128];
    scratch.ovector = ovec;
    scratch.npairs = (size_t)pairs;
    if (match_data && match_data->ovector) {
        scratch.ovector = match_data->ovector;
        scratch.npairs = match_data->npairs;
        if ((int)scratch.npairs < pairs) pairs = (int)scratch.npairs;
    }

    for (;;) {
        int rc = pcre2_match_8(code, subject, slen, at, 0, &scratch, mcontext);
        if (rc < 0) break;
        size_t so = 0, eo = 0;
        if (scratch.ovector && scratch.npairs > 0) {
            so = scratch.ovector[0];
            eo = scratch.ovector[1];
        }
        if (so == PCRE2_UNSET || eo == PCRE2_UNSET) break;

        out = append_bytes((char *)outputbuffer, out, cap, (const char *)subject + copied_until, so - copied_until);

        for (size_t i = 0; i < rlen; i++) {
            unsigned char c = replacement[i];
            if (c == '$' && i + 1 < rlen) {
                unsigned char d = replacement[i + 1];
                if (d >= '0' && d <= '9') {
                    int g = d - '0';
                    if (g <= code->nsub && scratch.ovector && (size_t)(2 * g + 1) < scratch.npairs * 2) {
                        PCRE2_SIZE gs = scratch.ovector[2 * g];
                        PCRE2_SIZE ge = scratch.ovector[2 * g + 1];
                        if (gs != PCRE2_UNSET && ge != PCRE2_UNSET) {
                            out = append_bytes((char *)outputbuffer, out, cap, (const char *)subject + gs, ge - gs);
                        }
                    }
                    i++;
                    continue;
                }
                if (d == '$') {
                    out = append_bytes((char *)outputbuffer, out, cap, "$", 1);
                    i++;
                    continue;
                }
            }
            out = append_bytes((char *)outputbuffer, out, cap, (const char *)&replacement[i], 1);
        }

        subs++;
        copied_until = eo;
        at = eo;
        if (!global) break;
        if (eo == so) {
            if (at >= slen) break;
            at++;
            copied_until = at;
        }
    }

    out = append_bytes((char *)outputbuffer, out, cap, (const char *)subject + copied_until, slen - copied_until);

    if (out < cap) {
        if (outputbuffer) ((char *)outputbuffer)[out] = 0;
        *outlengthptr = out;
        return subs;
    }
    if (options & PCRE2_SUBSTITUTE_OVERFLOW_LENGTH) {
        *outlengthptr = out + 1;
        return PCRE2_ERROR_NOMEMORY;
    }
    if (outputbuffer && cap > 0) ((char *)outputbuffer)[cap - 1] = 0;
    *outlengthptr = cap;
    return PCRE2_ERROR_NOMEMORY;
}
