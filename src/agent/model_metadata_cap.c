/* model_metadata_cap.c -- is_output_cap_error, to the current upstream wording.
 *
 * The port in model_metadata.c recognised an older, narrower set of messages: it required
 * "max_tokens" to appear AND one of eight ad-hoc substrings, and it truncated the message at 4096
 * bytes and at the first newline before lower-casing. Upstream now:
 *
 *   1. returns True outright when _completion_split_budget() reads the OpenAI-style parenthetical
 *      split ("(36865 in the messages, 40000 in the completion)" against "maximum context length is
 *      65536") and the prompt leaves at least one token -- that wording names neither max_tokens nor
 *      "output tokens", so the old substring list missed it entirely;
 *   2. accepts "tokens for the completion" as a mention;
 *   3. matches phrase GROUPS (all phrases of a group must be present), not loose substrings;
 *   4. treats SGLang's explicit "N tokens from the input messages" against "maximum context length
 *      of M tokens" as a genuine input overflow when the input alone fills the window.
 *
 * Python lowercases the WHOLE message (`error_msg.lower()`), so this does too.
 */
#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------- helpers --- */

static char *lower_dup(const char *s) {
    size_t n = strlen(s);
    char *d = (char *)malloc(n + 1);
    if (!d) return NULL;
    for (size_t i = 0; i < n; i++) d[i] = (char)tolower((unsigned char)s[i]);
    d[n] = 0;
    return d;
}

static const char *skip_ws(const char *p) {
    while (*p && isspace((unsigned char)*p)) p++;
    return p;
}

/* first `needle` at or after p */
static const char *find(const char *p, const char *needle) {
    return strstr(p, needle);
}

/* digits starting at p (after optional leading spaces) -> value, else -1 */
static long number_at(const char *p, const char **after) {
    p = skip_ws(p);
    if (!isdigit((unsigned char)*p)) return -1;
    long v = 0;
    while (isdigit((unsigned char)*p)) {
        if (v < 100000000L) v = v * 10 + (*p - '0');
        p++;
    }
    if (after) *after = p;
    return v;
}

/* optional literal "tokens" followed by whitespace, else nothing */
static const char *opt_tokens(const char *p) {
    if (!strncmp(p, "tokens", 6)) {
        const char *q = p + 6;
        if (!*q || isspace((unsigned char)*q)) return skip_ws(q);
    }
    return p;
}

/* `maximum context length is (\d+)` */
static long ctx_len_is(const char *lower) {
    const char *p = find(lower, "maximum context length is");
    if (!p) return -1;
    return number_at(p + strlen("maximum context length is"), NULL);
}

/* `maximum context length of (\d+)\s*token` */
static long ctx_len_of(const char *lower) {
    const char *p = find(lower, "maximum context length of");
    if (!p) return -1;
    const char *after = NULL;
    long v = number_at(p + strlen("maximum context length of"), &after);
    if (v < 0) return -1;
    after = skip_ws(after);
    if (strncmp(after, "token", 5) != 0) return -1;
    return v;
}

/* `(\d+)\s*tokens from the input messages` */
static long input_messages_tokens(const char *lower) {
    const char *p = lower;
    while ((p = find(p, "tokens from the input messages")) != NULL) {
        /* walk backwards over the number */
        const char *q = p;
        while (q > lower && isspace((unsigned char)q[-1])) q--;
        const char *end = q;
        while (q > lower && isdigit((unsigned char)q[-1])) q--;
        if (q == end) { p += 31; continue; }
        long v = 0;
        for (const char *d = q; d < end; d++) {
            if (v < 100000000L) v = v * 10 + (*d - '0');
        }
        return v;
    }
    return -1;
}

/* _COMPLETION_SPLIT_RE:  \( (\d+) \s+ (?:tokens\s+)? in (the messages|your prompt|the prompt)
 *                          \s* [;,] \s* (\d+) \s+ (?:tokens\s+)? (in|for) the completion \)      */
static int completion_split_budget(const char *lower, long *prompt_out) {
    static const char *const subjects[] = { "the messages", "your prompt", "the prompt" };
    const char *p = lower;
    while ((p = find(p, "in ")) != NULL) {
        const char *in_pos = p;          /* the prompt figure sits BEFORE this "in <subject>" */
        const char *after_in = p + 3;
        int matched = 0;
        for (size_t i = 0; i < sizeof subjects / sizeof subjects[0]; i++) {
            size_t sl = strlen(subjects[i]);
            if (!strncmp(after_in, subjects[i], sl)) {
                const char *q = skip_ws(after_in + sl);
                if (*q == ';' || *q == ',') { matched = 1; p = q + 1; break; }
            }
        }
        if (!matched) { p = after_in; continue; }

        const char *after = NULL;
        long req = number_at(p, &after);
        if (req < 0) { p++; continue; }
        /* the regex has \s+ between the second figure and the optional "tokens" */
        const char *t = opt_tokens(skip_ws(after));
        if (!strncmp(t, "in the completion)", 18) || !strncmp(t, "for the completion)", 19)) {
            /* the prompt figure sits before the "in <subject>" we matched */
            const char *q = in_pos;
            while (q > lower && isspace((unsigned char)q[-1])) q--;
            const char *dend = q;
            while (q > lower && isdigit((unsigned char)q[-1])) q--;
            if (q == dend) { p++; continue; }
            /* the regex opens with a literal '(' before the prompt figure */
            const char *open = q;
            while (open > lower && isspace((unsigned char)open[-1])) open--;
            if (open == lower || open[-1] != '(') { p++; continue; }
            long prompt_tokens = 0;
            for (const char *d = q; d < dend; d++) {
                if (prompt_tokens < 100000000L) prompt_tokens = prompt_tokens * 10 + (*d - '0');
            }
            *prompt_out = prompt_tokens;
            return 1;
        }
        p++;
    }
    return 0;
}

/* _any_phrase_group: a group matches only when ALL of its phrases are present. */
static int group_all(const char *text, const char *const *phrases) {
    for (int i = 0; phrases[i]; i++)
        if (!find(text, phrases[i])) return 0;
    return 1;
}

static const char *const G_RANGE[]     = { "range of max_tokens should be", NULL };
static const char *const G_AVAIL_US[]  = { "available_tokens", NULL };
static const char *const G_AVAIL_SP[]  = { "available tokens", NULL };
static const char *const G_OUT_CTX[]   = { "in the output", "maximum context length", NULL };
static const char *const G_REQ_OUT[]   = { "requested", "output tokens", NULL };
static const char *const G_SHOULD_BE[] = { "should be", NULL };
static const char *const G_LTE[]       = { "less than or equal", NULL };
static const char *const G_MUST_BE[]   = { "must be", NULL };
static const char *const G_EXCEEDS[]   = { "exceeds model", "maximum output tokens", NULL };
static const char *const G_OUT_LIMIT[] = { "output limit", NULL };
static const char *const G_MAX_ALLOW[] = { "maximum allowed number of output tokens", NULL };
static const char *const G_TOO_LARGE[] = { "max_tokens is too large", "supports at most", NULL };
static const char *const G_SGLANG[]    = { "tokens from the input messages", "tokens for the completion", NULL };
static const char *const G_LIMITED[]   = { "limited to", NULL };

static int any_phrase_group(const char *text) {
    static const char *const *const groups[] = {
        G_RANGE, G_AVAIL_US, G_AVAIL_SP, G_OUT_CTX, G_REQ_OUT, G_SHOULD_BE, G_LTE,
        G_MUST_BE, G_EXCEEDS, G_OUT_LIMIT, G_MAX_ALLOW, G_TOO_LARGE, G_SGLANG, G_LIMITED,
    };
    for (size_t g = 0; g < sizeof groups / sizeof groups[0]; g++)
        if (group_all(text, groups[g])) return 1;
    return 0;
}

static int input_overflow_signal(const char *text) {
    static const char *const signals[] = {
        "prompt is too long", "prompt too long", "input is too long", "input token",
        "prompt length", "prompt contains", "reduce the length",
    };
    for (size_t i = 0; i < sizeof signals / sizeof signals[0]; i++)
        if (find(text, signals[i])) return 1;
    return 0;
}

int mm_cap_is_output_cap_error(const char *error_msg) {
    if (!error_msg) return 0;
    char *lower = lower_dup(error_msg);
    if (!lower) return 0;

    int verdict = 0;
    long prompt_tokens = 0;
    if (completion_split_budget(lower, &prompt_tokens)) {
        long ctx = ctx_len_is(lower);
        if (ctx > 0) {
            long available = ctx - prompt_tokens;
            if (available >= 1) { verdict = 1; goto done; }
        }
    }

    int mentions = (find(lower, "max_tokens") != NULL) || (find(lower, "max_output_tokens") != NULL) ||
                   (find(lower, "max_completion_tokens") != NULL) ||
                   (find(lower, "tokens for the completion") != NULL);
    if (!mentions || !any_phrase_group(lower)) { verdict = 0; goto done; }
    if (input_overflow_signal(lower)) { verdict = 0; goto done; }

    long win = ctx_len_of(lower);
    long in_tok = input_messages_tokens(lower);
    if (win > 0 && in_tok >= 0 && in_tok >= win) { verdict = 0; goto done; }

    verdict = 1;
done:
    free(lower);
    return verdict;
}
