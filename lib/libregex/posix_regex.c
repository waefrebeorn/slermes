/* A POSIX regular-expression engine in C11.
 *
 * The tree calls regcomp/regexec in dozens of places; on this platform <regex.h> is TRE, so every
 * one of those calls was an import of libtre-5.dll. slermes is being made self-contained, and a
 * regex engine is small enough to own: extended syntax, alternation, groups, the common Perl-style
 * shorthands, back-references, and the POSIX flags the call sites actually pass.
 *
 * Matching is backtracking over a compiled instruction list. That is the right trade here: patterns
 * are short and subjects are lines of text, so the exponential worst case is theoretical, while a
 * DFA would cost the submatch tracking that redaction needs.
 *
 * The compiler emits instructions strictly in order, so a fragment "falls through" to whatever was
 * emitted next: only branch targets (SPLIT, JMP) ever need patching. Every target is known at the
 * moment it is patched except "after the body", which is just the program counter after compiling
 * the body. Keeping that invariant is what makes the quantifiers below short enough to read.
 */

#include "regex.h"

#include <stdlib.h>
#include <string.h>

#define REX_MAX_PROG    16384
#define REX_MAX_GROUPS  32
#define REX_MAX_REPEAT  200

enum {
    OP_CHAR = 1, OP_ANY, OP_CLASS, OP_SPLIT, OP_JMP, OP_SAVE,
    OP_BOL, OP_EOL, OP_MATCH, OP_BACKREF, OP_WORDB
};

typedef struct {
    int op;
    int a, b;
    int c;
    unsigned char cls[32];
} rex_inst_t;

struct rex_prog {
    rex_inst_t inst[REX_MAX_PROG];
    int n;
    int nsub;
    int icase;
    int newline;
    int nosub;
    int anchored;
    int pcre_dot;   /* PCRE: '.' excludes newline unless DOTALL. POSIX: '.' matches it. */
    int dotall;
    int error;
};

static int emit(struct rex_prog *p, int op, int a, int b, int c) {
    if (p->n >= REX_MAX_PROG) { p->error = REG_ESPACE; return 0; }
    rex_inst_t *in = &p->inst[p->n];
    memset(in, 0, sizeof *in);
    in->op = op;
    in->a = a;
    in->b = b;
    in->c = c;
    return p->n++;
}

static void cls_set(unsigned char *cls, int c) {
    if (c >= 0 && c < 256) cls[c >> 3] |= (unsigned char)(1u << (c & 7));
}

static void cls_range(unsigned char *cls, int lo, int hi) {
    for (int c = lo; c <= hi; c++) cls_set(cls, c);
}

static void cls_negate(unsigned char *cls) {
    for (int i = 0; i < 32; i++) cls[i] = (unsigned char)~cls[i];
}

static int is_word_char(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

static void cls_shorthand(unsigned char *cls, int code) {
    switch (code) {
    case 'd':
        cls_range(cls, '0', '9');
        break;
    case 'w':
        cls_range(cls, 'a', 'z');
        cls_range(cls, 'A', 'Z');
        cls_range(cls, '0', '9');
        cls_set(cls, '_');
        break;
    case 's':
        cls_set(cls, ' ');
        cls_set(cls, 9);
        cls_set(cls, 10);
        cls_set(cls, 11);
        cls_set(cls, 12);
        cls_set(cls, 13);
        break;
    default:
        break;
    }
}

static void compile_seq(struct rex_prog *p, const char *pat, int begin, int end);
static void compile_alt(struct rex_prog *p, const char *pat, int begin, int end);

/* Find the parenthesis that closes the group opened at `begin`, and where its body starts. */
static void find_group_end(const char *pat, int begin, int end, int *close_out, int *inner_begin) {
    int depth = 1;
    int i = begin + 1;   /* the opening parenthesis at begin already accounted for */
    int in_class = 0;
    *close_out = -1;
    *inner_begin = begin + 1;
    while (i < end) {
        int ch = (unsigned char)pat[i];
        if (ch == 92) { i += 2; continue; }
        if (in_class) {
            if (ch == ']') in_class = 0;
            i++;
            continue;
        }
        if (ch == '[') { in_class = 1; i++; continue; }
        if (ch == '(') depth++;
        else if (ch == ')') {
            depth--;
            if (depth == 0) { *close_out = i; *inner_begin = begin + 1; return; }
        }
        i++;
    }
}

/* Length of the single atom that starts at `begin`. */
static int atom_end(const char *pat, int begin, int end) {
    int ch = (unsigned char)pat[begin];
    if (ch == 92) return (begin + 1 < end) ? begin + 2 : end;
    if (ch == '[') {
        int i = begin + 1;
        int first = 1;
        while (i < end && (pat[i] != ']' || first)) {
            if (pat[i] == 92 && i + 1 < end) { i += 2; first = 0; continue; }
            /* A POSIX class inside the bracket, [[:space:]], ends with ':]' -- the
             * inner ']' is NOT the end of the bracket expression, so stopping there
             * truncated the atom and left the class parser reading past it (every
             * pattern using [[:...:]] failed to compile). */
            if (pat[i] == '[' && i + 1 < end && pat[i + 1] == ':') {
                int j = i + 2;
                while (j + 1 < end && !(pat[j] == ':' && pat[j + 1] == ']')) j++;
                if (j + 1 < end) { i = j + 2; first = 0; continue; }
            }
            first = 0;
            i++;
        }
        return (i < end) ? i + 1 : end;
    }
    if (ch == '(') {
        int close_at = -1, inner = begin + 1;
        find_group_end(pat, begin, end, &close_at, &inner);
        return close_at < 0 ? end : close_at + 1;
    }
    return begin + 1;
}

/* Compile one atom occupying exactly [begin,end), no quantifier. */
static void compile_atom(struct rex_prog *p, const char *pat, int begin, int end) {
    if (p->error || begin >= end) return;
    int ch = (unsigned char)pat[begin];

    if (ch == '(') {
        int close_at = -1, inner = begin + 1;
        find_group_end(pat, begin, end, &close_at, &inner);
        if (close_at < 0) { p->error = 4; return; }
        int capture = 1;
        if (inner + 1 < close_at && pat[inner] == '?' && pat[inner + 1] == ':') {
            capture = 0;
            inner += 2;
        }
        if (capture) {
            p->nsub++;
            emit(p, OP_SAVE, 0, 0, 2 * p->nsub);
        }
        compile_alt(p, pat, inner, close_at);   /* a group body may itself alternate */
        if (capture) emit(p, OP_SAVE, 0, 0, 2 * p->nsub + 1);
        return;
    }

    if (ch == '[') {
        int i = begin + 1;
        unsigned char cls[32];
        memset(cls, 0, sizeof cls);
        int negate = 0;
        if (i < end && pat[i] == '^') { negate = 1; i++; }
        int first = 1;
        while (i < end && (pat[i] != ']' || first)) {
            first = 0;
            int c = (unsigned char)pat[i];
            /* POSIX bracket classes: [[:space:]], [[:alnum:]], [[:digit:]], ...
             * This parser had NO support for them, so a pattern written the POSIX way
             * compiled into a class of the literal characters '[', ':', 's', 'p', ... and
             * matched essentially nothing -- silently, with no compile error. Ports of
             * Python re patterns hit it constantly because \s used to be translated to
             * [[:space:]] (see slermes_regex.c) and because ported patterns copy POSIX
             * classes verbatim from the Python source. */
            if (c == '[' && i + 1 < end && pat[i + 1] == ':') {
                int j = i + 2;
                while (j + 1 < end && !(pat[j] == ':' && pat[j + 1] == ']')) j++;
                if (j + 1 < end) {
                    char name[16];
                    int nl = j - (i + 2);
                    if (nl > 15) nl = 15;
                    memcpy(name, pat + i + 2, (size_t)nl);
                    name[nl] = 0;
                    if (!strcmp(name, "space")) cls_shorthand(cls, 's');
                    else if (!strcmp(name, "digit")) cls_shorthand(cls, 'd');
                    else if (!strcmp(name, "alnum")) { cls_range(cls, 'a', 'z'); cls_range(cls, 'A', 'Z'); cls_range(cls, '0', '9'); }
                    else if (!strcmp(name, "alpha")) { cls_range(cls, 'a', 'z'); cls_range(cls, 'A', 'Z'); }
                    else if (!strcmp(name, "upper")) cls_range(cls, 'A', 'Z');
                    else if (!strcmp(name, "lower")) cls_range(cls, 'a', 'z');
                    else if (!strcmp(name, "xdigit")) { cls_range(cls, '0', '9'); cls_range(cls, 'a', 'f'); cls_range(cls, 'A', 'F'); }
                    else if (!strcmp(name, "punct")) { cls_range(cls, 33, 47); cls_range(cls, 58, 64); cls_range(cls, 91, 96); cls_range(cls, 123, 126); }
                    else if (!strcmp(name, "blank")) { cls_set(cls, ' '); cls_set(cls, 9); }
                    else if (!strcmp(name, "cntrl")) { cls_range(cls, 0, 31); cls_set(cls, 127); }
                    else if (!strcmp(name, "print")) cls_range(cls, 32, 126);
                    else if (!strcmp(name, "graph")) cls_range(cls, 33, 126);
                    else if (!strcmp(name, "word")) cls_shorthand(cls, 'w');
                    i = j + 2;
                    first = 0;
                    continue;
                }
            }
            if (c == 92 && i + 1 < end) {
                int e = (unsigned char)pat[i + 1];
                if (e == 'd' || e == 'w' || e == 's') { cls_shorthand(cls, e); i += 2; continue; }
                if (e == 'D' || e == 'W' || e == 'S') {
                    unsigned char tmp[32];
                    memset(tmp, 0, sizeof tmp);
                    cls_shorthand(tmp, e - 'A' + 'a');
                    cls_negate(tmp);
                    for (int k = 0; k < 32; k++) cls[k] |= tmp[k];
                    i += 2;
                    continue;
                }
                int lit = e;
                if (e == 'n') lit = 10;
                else if (e == 't') lit = 9;
                else if (e == 'r') lit = 13;
                cls_set(cls, lit);
                i += 2;
                continue;
            }
            if (i + 2 < end && pat[i + 1] == '-' && pat[i + 2] != ']') {
                cls_range(cls, c, (unsigned char)pat[i + 2]);
                i += 3;
                continue;
            }
            cls_set(cls, c);
            i++;
        }
        if (i >= end) { p->error = 4; return; }
        if (negate) cls_negate(cls);
        int idx = emit(p, OP_CLASS, 0, 0, 0);
        memcpy(p->inst[idx].cls, cls, sizeof cls);
        return;
    }

    if (ch == '.') {
        /* Whether '.' may cross a newline is decided here, once, from the dialect and its
         * flags: POSIX matches it unless REG_NEWLINE; PCRE does not unless DOTALL. */
        int exclude_newline = p->pcre_dot ? !p->dotall : p->newline;
        emit(p, OP_ANY, 0, 0, exclude_newline ? 1 : 0);
        return;
    }
    if (ch == '^') { emit(p, OP_BOL, 0, 0, 0); return; }
    if (ch == '$') { emit(p, OP_EOL, 0, 0, 0); return; }

    if (ch == 92) {
        if (begin + 1 >= end) { p->error = 4; return; }
        int e = (unsigned char)pat[begin + 1];
        if (e == 'b' || e == 'B') { emit(p, OP_WORDB, 0, 0, e == 'b' ? 1 : 0); return; }
        if (e >= '1' && e <= '9') { emit(p, OP_BACKREF, 0, 0, e - '0'); return; }
        if (e == 'd' || e == 'w' || e == 's' || e == 'D' || e == 'W' || e == 'S') {
            unsigned char cls[32];
            memset(cls, 0, sizeof cls);
            int lower = (e >= 'a' && e <= 'z') ? e : e - 'A' + 'a';
            cls_shorthand(cls, lower);
            if (e >= 'A' && e <= 'Z') cls_negate(cls);
            int idx = emit(p, OP_CLASS, 0, 0, 0);
            memcpy(p->inst[idx].cls, cls, sizeof cls);
            return;
        }
        int lit = e;
        if (e == 'n') lit = 10;
        else if (e == 't') lit = 9;
        else if (e == 'r') lit = 13;
        else if (e == '0') lit = 0;
        if (p->icase && lit >= 'A' && lit <= 'Z') lit += 32;
        emit(p, OP_CHAR, 0, 0, lit);
        return;
    }

    int lit = ch;
    if (p->icase && lit >= 'A' && lit <= 'Z') lit += 32;
    emit(p, OP_CHAR, 0, 0, lit);
}

static int parse_uint(const char *pat, int end, int *i, int *out) {
    int v = 0, got = 0;
    while (*i < end && pat[*i] >= '0' && pat[*i] <= '9') {
        if (v < 100000) v = v * 10 + (pat[*i] - '0');
        (*i)++;
        got = 1;
    }
    *out = v;
    return got;
}

/* Star: split first so the atom can be skipped entirely. */
static void repeat_star(struct rex_prog *p, const char *pat, int a0, int a1) {
    int split = emit(p, OP_SPLIT, 0, 0, 0);
    p->inst[split].a = split + 1;
    int body_start = p->n;
    (void)body_start;
    compile_atom(p, pat, a0, a1);
    emit(p, OP_JMP, split, 0, 0);
    p->inst[split].b = p->n;
}

/* Plus: atom once, then a split that points back at it. */
static void repeat_plus(struct rex_prog *p, const char *pat, int a0, int a1) {
    int body_start = p->n;
    compile_atom(p, pat, a0, a1);
    int split = emit(p, OP_SPLIT, body_start, 0, 0);
    p->inst[split].b = split + 1;
}

/* Atom at most once. */
static void repeat_opt(struct rex_prog *p, const char *pat, int a0, int a1) {
    int split = emit(p, OP_SPLIT, 0, 0, 0);
    p->inst[split].a = split + 1;
    compile_atom(p, pat, a0, a1);
    p->inst[split].b = p->n;
}

static void compile_seq(struct rex_prog *p, const char *pat, int begin, int end) {
    int i = begin;
    while (i < end && !p->error) {
        int ch = (unsigned char)pat[i];
        if (ch == '|' || ch == ')') break;
        if (ch == '*' || ch == '+' || ch == '?') { p->error = 2; return; }

        int a0 = i;
        int a1 = atom_end(pat, i, end);
        i = a1;

        int min = -1, max = -1;
        while (i < end) {
            int q = (unsigned char)pat[i];
            if (q == '*') { min = 0; max = -1; i++; }
            else if (q == '+') { min = 1; max = -1; i++; }
            else if (q == '?') { min = 0; max = 1; i++; }
            else if (q == '{') {
                int j = i + 1, lo = 0, hi = -1;
                if (!parse_uint(pat, end, &j, &lo)) { p->error = 4; return; }
                if (j < end && pat[j] == ',') {
                    j++;
                    if (!parse_uint(pat, end, &j, &hi)) hi = -1;
                } else {
                    hi = lo;
                }
                if (j >= end || pat[j] != '}') { p->error = 4; return; }
                i = j + 1;
                min = lo;
                max = hi;
            } else {
                break;
            }
            if (i < end && pat[i] == '?') i++;   /* lazy form behaves the same here */
            if (min > REX_MAX_REPEAT || max > REX_MAX_REPEAT) { p->error = REG_ESPACE; return; }
        }

        if (min < 0) {
            compile_atom(p, pat, a0, a1);
        } else if (min == 0 && max == -1) {
            repeat_star(p, pat, a0, a1);
        } else if (min == 1 && max == -1) {
            repeat_plus(p, pat, a0, a1);
        } else if (min == 0 && max == 1) {
            repeat_opt(p, pat, a0, a1);
        } else {
            for (int k = 0; k < min; k++) compile_atom(p, pat, a0, a1);
            if (max == -1) repeat_star(p, pat, a0, a1);
            else for (int k = min; k < max; k++) repeat_opt(p, pat, a0, a1);
        }
    }
}

static int top_level_bar(const char *pat, int begin, int end) {
    int depth = 0, in_class = 0;
    for (int i = begin; i < end; i++) {
        int ch = (unsigned char)pat[i];
        if (ch == 92) { i++; continue; }
        if (in_class) { if (ch == ']') in_class = 0; continue; }
        if (ch == '[') { in_class = 1; continue; }
        if (ch == '(') depth++;
        else if (ch == ')') depth--;
        else if (ch == '|' && depth == 0) return i;
    }
    return -1;
}

static void compile_alt(struct rex_prog *p, const char *pat, int begin, int end) {
    int bar = top_level_bar(pat, begin, end);
    if (bar < 0) { compile_seq(p, pat, begin, end); return; }
    int split = emit(p, OP_SPLIT, 0, 0, 0);
    p->inst[split].a = split + 1;
    compile_alt(p, pat, begin, bar);
    int jmp = emit(p, OP_JMP, 0, 0, 0);
    p->inst[split].b = p->n;
    compile_alt(p, pat, bar + 1, end);
    p->inst[jmp].a = p->n;
}

static int fold_char(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }

static int class_has(const unsigned char *cls, int c) {
    if (c < 0 || c > 255) return 0;
    return (cls[c >> 3] >> (c & 7)) & 1;
}

static int match_here(const struct rex_prog *p, const char *s, int len, int pc, int pos, int *slots) {
    for (;;) {
        const rex_inst_t *in = &p->inst[pc];
        switch (in->op) {
        case OP_CHAR: {
            if (pos >= len) return 0;
            int c = (unsigned char)s[pos];
            if (p->icase) c = fold_char(c);
            if (c != in->c) return 0;
            pos++;
            pc++;
            break;
        }
        case OP_ANY:
            if (pos >= len) return 0;
            if (in->c && s[pos] == 10) return 0;
            pos++;
            pc++;
            break;
        case OP_CLASS: {
            if (pos >= len) return 0;
            int c = (unsigned char)s[pos];
            int hit = class_has(in->cls, c);
            if (!hit && p->icase) hit = class_has(in->cls, fold_char(c));
            if (!hit) return 0;
            pos++;
            pc++;
            break;
        }
        case OP_SPLIT: {
            int save[2 * REX_MAX_GROUPS];
            memcpy(save, slots, sizeof save);
            if (match_here(p, s, len, in->a, pos, slots)) return 1;
            memcpy(slots, save, sizeof save);
            pc = in->b;
            break;
        }
        case OP_JMP:
            pc = in->a;
            break;
        case OP_SAVE:
            if (in->c >= 0 && in->c < 2 * REX_MAX_GROUPS) slots[in->c] = pos;
            pc++;
            break;
        case OP_BOL:
            if (pos != 0 && !(p->newline && s[pos - 1] == 10)) return 0;
            pc++;
            break;
        case OP_EOL:
            if (pos != len && !(p->newline && s[pos] == 10)) return 0;
            pc++;
            break;
        case OP_WORDB: {
            int before = pos > 0 && is_word_char((unsigned char)s[pos - 1]);
            int after = pos < len && is_word_char((unsigned char)s[pos]);
            if ((before != after) != (in->c != 0)) return 0;
            pc++;
            break;
        }
        case OP_BACKREF: {
            int g = in->c;
            if (g <= 0 || 2 * g + 1 >= 2 * REX_MAX_GROUPS) return 0;
            int s0 = slots[2 * g], e0 = slots[2 * g + 1];
            if (s0 < 0 || e0 < 0) return 0;
            int gl = e0 - s0;
            if (pos + gl > len) return 0;
            for (int k = 0; k < gl; k++) {
                int ca = (unsigned char)s[pos + k], cb = (unsigned char)s[s0 + k];
                if (p->icase) { ca = fold_char(ca); cb = fold_char(cb); }
                if (ca != cb) return 0;
            }
            pos += gl;
            pc++;
            break;
        }
        case OP_MATCH:
            return 1;
        default:
            return 0;
        }
    }
}

int regcomp(regex_t *re, const char *pattern, int flags) {
    if (!re || !pattern) return 1;
    re->priv = NULL;
    re->re_nsub = 0;

    struct rex_prog *p = calloc(1, sizeof *p);
    if (!p) return REG_ESPACE;
    p->icase = (flags & REG_ICASE) ? 1 : 0;
    p->anchored = (flags & REX_ANCHORED) ? 1 : 0;
    p->pcre_dot = (flags & REX_PCRE_DOT) ? 1 : 0;
    p->dotall = (flags & REX_DOTALL) ? 1 : 0;
    p->newline = (flags & REG_NEWLINE) ? 1 : 0;
    p->nosub = (flags & REG_NOSUB) ? 1 : 0;

    int len = (int)strlen(pattern);
    /* Slots 0 and 1 bracket the whole match: without them regexec can only report the start,
     * because an ungrouped pattern emits no SAVE at all. */
    emit(p, OP_SAVE, 0, 0, 0);
    compile_alt(p, pattern, 0, len);
    emit(p, OP_SAVE, 0, 0, 1);
    emit(p, OP_MATCH, 0, 0, 0);

    if (p->error) { int e = p->error; free(p); return e; }
    re->priv = p;
    re->re_nsub = (size_t)p->nsub;
    return 0;
}

/* The one search loop. regexec and regexec_from differ only in where the search may begin. */
static int rex_search(const regex_t *re, const char *str, size_t len, size_t from,
                      size_t nmatch, regmatch_t pmatch[]) {
    if (!re || !re->priv || !str) return REG_NOMATCH;
    const struct rex_prog *p = re->priv;
    int slen = (int)len;
    int first = p->anchored ? 0 : (int)from;
    int slots[2 * REX_MAX_GROUPS];

    if (first > slen) return REG_NOMATCH;
    for (int start = first; start <= slen; start++) {
        for (int i = 0; i < 2 * REX_MAX_GROUPS; i++) slots[i] = -1;
        if (match_here(p, str, slen, 0, start, slots)) {
            if (pmatch && nmatch > 0 && !p->nosub) {
                for (size_t g = 0; g < nmatch; g++) {
                    pmatch[g].rm_so = -1;
                    pmatch[g].rm_eo = -1;
                }
                pmatch[0].rm_so = start;
                pmatch[0].rm_eo = (slots[1] >= 0) ? slots[1] : start;
                for (int g = 1; g < (int)nmatch && g <= p->nsub; g++) {
                    pmatch[g].rm_so = slots[2 * g];
                    pmatch[g].rm_eo = slots[2 * g + 1];
                }
            }
            return 0;
        }
        if (p->anchored) break;
    }
    return REG_NOMATCH;
}

int regexec(const regex_t *re, const char *str, size_t nmatch, regmatch_t pmatch[], int eflags) {
    (void)eflags;
    if (!re || !str) return REG_NOMATCH;
    return rex_search(re, str, strlen(str), 0, nmatch, pmatch);
}

int regexec_from(const regex_t *re, const char *str, size_t len, size_t from,
                 size_t nmatch, regmatch_t pmatch[]) {
    return rex_search(re, str, len, from, nmatch, pmatch);
}

size_t regerror(int errcode, const regex_t *re, char *buf, size_t size) {
    (void)re;
    const char *msg = "regex error";
    switch (errcode) {
    case 0: msg = "no error"; break;
    case REG_NOMATCH: msg = "no match"; break;
    case REG_ESPACE: msg = "out of memory or pattern too large"; break;
    case 2: msg = "quantifier without atom"; break;
    case 4: msg = "unmatched bracket or parenthesis"; break;
    default: break;
    }
    size_t n = strlen(msg);
    if (buf && size > 0) {
        size_t copy = (n < size - 1) ? n : size - 1;
        memcpy(buf, msg, copy);
        buf[copy] = 0;
    }
    return n + 1;
}

void regfree(regex_t *re) {
    if (!re) return;
    free(re->priv);
    re->priv = NULL;
    re->re_nsub = 0;
}
