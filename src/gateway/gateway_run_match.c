/*
 * gateway_run_match.c — provider-error pattern matchers + secret redaction.
 *
 * Split from port_gateway_run.c (soul.md: self-contained modules). Pure
 * string matching/redaction; no file-scope state.
 */
#include "gateway_run_match.h"
#include <string.h>
#include <ctype.h>

/* Anchored-prefix helpers mirroring _GATEWAY_PROVIDER_ERROR_SHAPE_RE:
 * ^\s*(\W*\s*)?(MARKERS) with IGNORECASE; \s+ between marker words. */
static const char *gw_skip_ws(const char *p) {
    while (*p && isspace((unsigned char)*p)) p++;
    return p;
}

static int gw_is_word_char(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') || c == '_';
}

/* Match literal word (case-insensitive) at p; returns end pointer or NULL. */
static const char *gw_match_word(const char *p, const char *word) {
    size_t n = strlen(word);
    for (size_t i = 0; i < n; i++) {
        if (tolower((unsigned char)p[i]) != word[i]) return NULL;
    }
    return p + n;
}

/* Match word, then require 1+ whitespace, advance past it. */
static const char *gw_match_word_ws(const char *p, const char *word) {
    const char *e = gw_match_word(p, word);
    if (!e) return NULL;
    if (!isspace((unsigned char)*e)) return NULL;
    return gw_skip_ws(e);
}

static int gw_match_digits(const char **pp, int want) {
    const char *p = *pp;
    int n = 0;
    while (p[n] >= '0' && p[n] <= '9') n++;
    if (n != want) return 0;
    *pp = p + n;
    return 1;
}

static int gw_provider_marker_at(const char *p) {
    const char *q;
    /* api\s+(?:call\s+)?failed */
    if ((q = gw_match_word_ws(p, "api"))) {
        const char *q2 = gw_match_word_ws(q, "call");
        if (q2) q = q2;
        if (gw_match_word(q, "failed")) return 1;
    }
    /* provider\s+authentication\s+failed */
    if ((q = gw_match_word_ws(p, "provider"))) {
        if ((q = gw_match_word_ws(q, "authentication"))) {
            if (gw_match_word(q, "failed")) return 1;
        }
    }
    /* non-retryable\s+error */
    if ((q = gw_match_word_ws(p, "non-retryable"))) {
        if (gw_match_word(q, "error")) return 1;
    }
    /* rate\s+limited\s+after\s+\d+\s+(?:retries|attempts?)\b */
    if ((q = gw_match_word_ws(p, "rate"))) {
        if ((q = gw_match_word_ws(q, "limited"))) {
            if ((q = gw_match_word_ws(q, "after"))) {
                const char *d = q;
                while (*d >= '0' && *d <= '9') d++;
                if (d > q && isspace((unsigned char)*d)) {
                    const char *w = gw_skip_ws(d);
                    const char *e1 = gw_match_word(w, "retries");
                    const char *e2 = gw_match_word(w, "attempt");
                    if (e2 && *e2 == 's') e2++;
                    if ((e1 && !gw_is_word_char((unsigned char)*e1)) ||
                        (e2 && !gw_is_word_char((unsigned char)*e2)))
                        return 1;
                }
            }
        }
    }
    /* error\s+code\s*: */
    if ((q = gw_match_word_ws(p, "error"))) {
        if ((q = gw_match_word_ws(q, "code"))) {
            if (*q == ':') return 1;
        }
    }
    /* http\s*\d{3}\b */
    if ((q = gw_match_word(p, "http"))) {
        while (isspace((unsigned char)*q)) q++;
        const char *d = q;
        if (gw_match_digits(&d, 3) && !gw_is_word_char((unsigned char)*d))
            return 1;
    }
    /* incorrect\s+api\s+key / invalid\s+api\s+key */
    if ((q = gw_match_word_ws(p, "incorrect")) || (q = gw_match_word_ws(p, "invalid"))) {
        if ((q = gw_match_word_ws(q, "api"))) {
            if (gw_match_word(q, "key")) return 1;
        }
    }
    /* unexpected\s+status\s+\d{3}\s+(?:[A-Za-z][\w' -]{0,40}|<unknown status code>): */
    if ((q = gw_match_word_ws(p, "unexpected"))) {
        if ((q = gw_match_word_ws(q, "status"))) {
            const char *d = q;
            if (gw_match_digits(&d, 3) && isspace((unsigned char)*d)) {
                const char *w = gw_skip_ws(d);
                if (gw_match_word(w, "<unknown status code>")) {
                    const char *e = w + strlen("<unknown status code>");
                    if (*e == ':') return 1;
                } else if (isalpha((unsigned char)*w)) {
                    int adv = 1;
                    const char *r = w + 1;
                    while (*r && adv <= 40 &&
                           (gw_is_word_char((unsigned char)*r) || *r == '\'' || *r == ' ' || *r == '-')) {
                        r++;
                        adv++;
                    }
                    if (*r == ':') return 1;
                }
            }
        }
    }
    /* (?:\w+\.)?(?:api\s*)?connection\s*(?:error|timeout) */
    {
        const char *c = p;
        const char *dot = strchr(p, '.');
        if (dot && dot > p) {
            int ok = 1;
            for (const char *k = p; k < dot; k++)
                if (!gw_is_word_char((unsigned char)*k)) ok = 0;
            if (ok) c = dot + 1;
        }
        const char *a = gw_match_word(c, "api");
        if (a) {
            while (isspace((unsigned char)*a)) a++;
            c = a;
        }
        if ((q = gw_match_word(c, "connection"))) {
            while (isspace((unsigned char)*q)) q++;
            if (gw_match_word(q, "error") || gw_match_word(q, "timeout"))
                return 1;
        }
    }
    /* (?:\w+\.)?connect\s*(?:error|timeout) */
    {
        const char *c = p;
        const char *dot = strchr(p, '.');
        if (dot && dot > p) {
            int ok = 1;
            for (const char *k = p; k < dot; k++)
                if (!gw_is_word_char((unsigned char)*k)) ok = 0;
            if (ok) c = dot + 1;
        }
        if ((q = gw_match_word(c, "connect"))) {
            while (isspace((unsigned char)*q)) q++;
            if (gw_match_word(q, "error") || gw_match_word(q, "timeout"))
                return 1;
        }
    }
    /* connection\s+refused|reset|aborted ; actively\s+refused */
    if ((q = gw_match_word_ws(p, "connection"))) {
        if (gw_match_word(q, "refused") || gw_match_word(q, "reset") ||
            gw_match_word(q, "aborted"))
            return 1;
    }
    if ((q = gw_match_word_ws(p, "actively"))) {
        if (gw_match_word(q, "refused")) return 1;
    }
    /* winerror\s+10061\b ; errno\s+111\b */
    if ((q = gw_match_word_ws(p, "winerror"))) {
        if (gw_match_word(q, "10061") && !gw_is_word_char((unsigned char)q[5]))
            return 1;
    }
    if ((q = gw_match_word_ws(p, "errno"))) {
        if (gw_match_word(q, "111") && !gw_is_word_char((unsigned char)q[3]))
            return 1;
    }
    /* all\s+connection\s+attempts\s+failed */
    if ((q = gw_match_word_ws(p, "all"))) {
        if ((q = gw_match_word_ws(q, "connection"))) {
            if ((q = gw_match_word_ws(q, "attempts"))) {
                if (gw_match_word(q, "failed")) return 1;
            }
        }
    }
    return 0;
}

bool match_provider_error_re(const char *text)
{
    if (!text) return false;
    const char *p = gw_skip_ws(text);
    /* optional (\W*\s*)? run: non-word chars then ws, only when followed by word char sequence handled by marker tries at each offset is overkill;
     * LIVE regex allows one \W* run; approximate by trying marker at p and after a single \W+ run. */
    if (gw_provider_marker_at(p)) return true;
    const char *r = p;
    while (*r && !gw_is_word_char((unsigned char)*r)) r++;
    if (r > p) {
        const char *w = gw_skip_ws(r);
        if (gw_provider_marker_at(w)) return true;
    }
    return false;
}

bool match_auth_error_re(const char *text)
{
    if (!text) return false;
    char lower[256];
    size_t len = strlen(text);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++)
        lower[i] = (char)tolower((unsigned char)text[i]);
    lower[len] = '\0';
    if (strstr(lower, "provider authentication failed")) return true;
    if (strstr(lower, "incorrect api key")) return true;
    if (strstr(lower, "invalid api key")) return true;
    if (strstr(lower, " 401")) return true;
    if (strstr(lower, "401 ")) return true;
    return false;
}

bool match_policy_re(const char *text)
{
    if (!text) return false;
    char lower[256];
    size_t len = strlen(text);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++)
        lower[i] = (char)tolower((unsigned char)text[i]);
    lower[len] = '\0';
    const char *patterns[] = {
        "cybersecurity risk", "security policy", "safety policy",
        "policy violation", "violate", "violates", "violated", "violation",
        "blocked because", "blocked by", "blocked under",
        "request was blocked", "request was rejected", "request blocked",
        "request rejected", "disallowed", "moderation",
        NULL
    };
    for (int i = 0; patterns[i]; i++) {
        if (strstr(lower, patterns[i]))
            return true;
    }
    return false;
}

bool match_rate_limit_re(const char *text)
{
    if (!text) return false;
    char lower[256];
    size_t len = strlen(text);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++)
        lower[i] = (char)tolower((unsigned char)text[i]);
    lower[len] = '\0';
    if (strstr(lower, "rate limit")) return true;
    if (strstr(lower, "rate-limited")) return true;
    if (strstr(lower, " 429")) return true;
    if (strstr(lower, "quota")) return true;
    if (strstr(lower, "usage limit")) return true;
    return false;
}

void apply_secret_patterns(const char *text, char *out, size_t out_size)
{
    /* Simple approach: scan for known secret patterns and replace.
     * C doesn't have regex built-in; use simple substring matching
     * for the known prefixes. This is the "belt" pass; the main
     * redaction happens via redact_sensitive_text() which uses full regex. */
    if (!out || out_size == 0) return;
    const char *p = text ? text : "";
    char buf[8192];
    size_t pos = 0;

    while (*p && pos < sizeof(buf) - 1) {
        /* Check known key prefixes */
        int sk_len = 0;

        /* sk-[A-Za-z0-9]... OpenAI style */
        if (p[0] == 's' && p[1] == 'k' && p[2] == '-') {
            sk_len = 3;
            while (sk_len < 50 && p[sk_len] &&
                   (isalnum((unsigned char)p[sk_len]) || p[sk_len] == '_' || p[sk_len] == '-'))
                sk_len++;
            if (sk_len >= 15) {
                for (int i = 0; i < sk_len && pos < sizeof(buf) - 1; i++) {
                    buf[pos++] = (i < 3) ? p[i] : '*';
                }
                p += sk_len;
                continue;
            }
        }

        buf[pos++] = *p;
        p++;
    }
    buf[pos] = '\0';

    size_t n = strlen(buf);
    if (n >= out_size) n = out_size - 1;
    memcpy(out, buf, n);
    out[n] = '\0';
}
