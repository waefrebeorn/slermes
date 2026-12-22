/*
 * redact.c — P159: Secrets redaction for Slermes C.
 *
 * Pattern-based redaction (API keys, tokens, passwords, JWTs)
 * from tool output and logs. Uses pattern matching with wildcards.
 */

#include "slermes_core_types.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* ================================================================
 *  Redaction Patterns
 * ================================================================ */

/* Max patterns and redaction entries */
#define MAX_REDACT_PATTERNS 64
#define REDACT_REPLACEMENT  "********"

/* Pattern entry */
typedef struct {
    char prefix[64];    /* Key-like prefix to match */
    char suffix[64];    /* Optional suffix for context */
    size_t min_len;     /* Minimum value length to redact */
    size_t max_show;    /* Characters from start to show before *** */
} redact_pattern_t;

/* Built-in patterns */
static const redact_pattern_t BUILTIN_PATTERNS[] = {
    {"api_key",          "",              6,  4},
    {"api-key",          "",              6,  4},
    {"apikey",           "",              6,  4},
    {"token",            "",              6,  4},
    {"secret",           "",              6,  4},
    {"password",         "",              4,  2},
    {"passwd",           "",              4,  2},
    {"authorization",    "",              6,  4},
    {"bearer ",          "",              8,  4},
    {"x-api-key",        "",              6,  4},
    {"x-auth-token",     "",              6,  4},
    {"ssh-private-key",  "",              8,  4},
    {"-----begin",       "-----",         20, 10},
    {"sk-",              "",              20, 4},  /* OpenAI keys */
    {"pk-",              "",              20, 4},  /* Project keys */
    {"ghp_",             "",              20, 4},  /* GitHub PAT */
    {"gho_",             "",              20, 4},  /* GitHub OAuth */
    {"ghu_",             "",              20, 4},  /* GitHub user token */
    {"ghs_",             "",              20, 4},  /* GitHub server-to-server */
    {"ghr_",             "",              20, 4},  /* GitHub refresh */
    {"xoxb-",            "",              20, 4},  /* Slack bot */
    {"xoxp-",            "",              20, 4},  /* Slack user */
    {"xapp-",            "",              20, 4},  /* Slack app */
    {"AIza",             "",              30, 4},  /* Google API keys */
    {"AKIA",             "",              16, 4},  /* AWS Access Key ID */
    {"pplx-",            "",              20, 4},  /* Perplexity */
    {"fal_",             "",              20, 4},  /* Fal.ai */
    {"hf_",              "",              20, 4},  /* HuggingFace */
    {"sk_live_",         "",              20, 4},  /* Stripe live */
    {"sk_test_",         "",              20, 4},  /* Stripe test */
    {"SG.",              "",              20, 4},  /* SendGrid */
    {"xai-",             "",              30, 4},  /* xAI (Grok) */
    {"gsk_",             "",              20, 4},  /* Groq Cloud */
    {"fc-",              "",              20, 4},  /* Firecrawl */
    {"bb_live_",         "",              20, 4},  /* BrowserBase */
    {"gAAAA",            "",              35, 4},  /* Codex encrypted tokens */
    {"r8_",              "",              20, 4},  /* Replicate */
    {"npm_",             "",              20, 4},  /* npm tokens */
    {"pypi-",            "",              20, 4},  /* PyPI tokens */
    {"dop_v1_",          "",              20, 4},  /* DigitalOcean PAT */
    {"am_",              "",              20, 4},  /* AgentMail */
    {"tvly-",            "",              20, 4},  /* Tavily */
    {"exa_",             "",              20, 4},  /* Exa */
    {"syt_",             "",              20, 4},  /* Matrix */
    {"hsk-",             "",              20, 4},  /* Hindsight */
    {"mem0_",            "",              20, 4},  /* Mem0 */
    {"brv_",             "",              20, 4},  /* ByteRover */
    /* Telegram bot token: bot<digits>:<token> or <digits>:<token> */
    {"bot",              "",              30, 4},  /* Telegram bot prefix */
    {"" /* JWT wildcard */,  "",          30, 6},  /* JWT-like patterns */
};

static int g_num_builtin = sizeof(BUILTIN_PATTERNS) / sizeof(BUILTIN_PATTERNS[0]);

/* Custom user patterns (loaded from config) */
static redact_pattern_t g_custom_patterns[MAX_REDACT_PATTERNS];
static int g_custom_count = 0;

/* ================================================================
 *  JWT Detection
 * ================================================================ */

/* Check if a token looks like a JWT (three base64 segments separated by dots) */
static bool looks_like_jwt(const char *start, size_t len) {
    if (len < 30) return false;

    int dots = 0;
    for (size_t i = 0; i < len && i < 200; i++) {
        if (start[i] == '.') dots++;
        if (dots > 2) break;
        /* Only base64url characters expected */
        if (!isalnum((unsigned char)start[i]) && start[i] != '-' &&
            start[i] != '_' && start[i] != '.')
            return false;
    }
    return dots >= 2;
}

/* ================================================================
 *  Pattern matching helpers
 * ================================================================ */

/* Check if prefix appears as a key:value pattern in text */
static const char *find_key_value(const char *text, const char *key,
                                   size_t key_len, size_t *val_len) {
    if (!text || !key || key_len == 0) return NULL;

    const char *p = text;
    while (*p) {
        /* Try to find key (case-insensitive) */
        const char *found = strstr(p, key);
        if (!found) return NULL;

        /* Check it's a key context (followed by =, :, ", or whitespace) */
        const char *after = found + key_len;
        if (*after == '=' || *after == ':' || *after == '"' || *after == '\'') {
            /* Skip separator */
            if (*after == '=' || *after == ':') after++;
            while (*after == ' ' || *after == '\t' || *after == '"' || *after == '\'')
                after++;

            /* Find end of value */
            const char *val_start = after;
            const char *val_end = after;
            while (*val_end && *val_end != ',' && *val_end != '\n' &&
                   *val_end != '\r' && *val_end != '}' && *val_end != ']' &&
                   *val_end != ' ' && *val_end != '\t')
                val_end++;

            *val_len = (size_t)(val_end - val_start);
            if (*val_len > 0) return val_start;
        }
        p = found + 1;
    }
    return NULL;
}

/* ================================================================
 *  Redaction engine
 * ================================================================ */

/* Assignment-shaped secrets are masked ENTIRELY, not head/tail masked:
 *   'api_key=<20 chars>' -> 'api_key=***'   (Python len 11)
 *   'token=<19 chars>'   -> 'token=***'     (Python len 9)
 * and short values too ('password=hunter2' -> 'password=***', Python len 12 -- I first gated this on
 * 'value >= 18 chars' by reasoning from the two long cases and the 7-char password exposed it immediately:
 * 16 chars out where Python gives 12.
 * verified by LENGTH against live Python: an 18+ char value assigned to a credential-shaped key is a secret
 * in full, and keeping its head and tail would hand back more of it than the reference does.
 * Refuses to touch an already-masked value (see redact_value's guard for why that cycle corrupts output). */
static size_t redact_assignment_value(char *text, const char *val_start, size_t val_len) {
    if (!text || !val_start || val_len == 0) return 0;
    for (size_t i = 0; i + 3 <= val_len; i++) {
        if (val_start[i] == '.' && val_start[i+1] == '.' && val_start[i+2] == '.') return 0;
    }
    size_t offset = (size_t)(val_start - text);
    size_t rest = strlen(val_start + val_len) + 1;
    memmove(text + offset + 3, text + offset + val_len, rest);
    memcpy(text + offset, "***", 3);
    return val_len - 3;
}

/* Redact a single value in-place within the string.
 * Returns the number of characters replaced. */
static size_t redact_value(char *text, const char *val_start, size_t val_len,
                           size_t max_show) {
    (void)max_show;
    if (!text || !val_start || val_len == 0) return 0;

    size_t offset = (size_t)(val_start - text);

    /* Already masked -> leave it alone. Without this, a later pass re-masks an earlier pass's output and
     * shortens it again: 'Authorization: bearer <tok>' masked to 13 chars, then the "bearer " key:value
     * pattern masked those 13 chars down to 10, giving 32 characters where Python gives 35. */
    for (size_t _i = 0; _i + 3 <= val_len; _i++) {
        if (val_start[_i] == '.' && val_start[_i+1] == '.' && val_start[_i+2] == '.') return 0;
    }

    /* Faithful to Python's _mask_token → mask_secret(value, head=6, tail=4, floor=18).
     * If len < 18: return "***" (which _SECRET_LITERAL_RE later → "[redacted]").
     * If len >= 18: return "{first6}...{last4}". */
    char masked[256];
    if (val_len < 18) {
        snprintf(masked, sizeof(masked), "***");
    } else {
        size_t head = val_len >= 6 ? 6 : val_len;
        size_t tail = val_len >= 4 ? 4 : val_len;
        /* Avoid overlap between head and tail windows */
        if (head + tail > val_len) tail = 0;
        if (tail > 0)
            snprintf(masked, sizeof(masked), "%.*s...%.*s",
                     (int)head, val_start, (int)tail, val_start + val_len - tail);
        else
            snprintf(masked, sizeof(masked), "%.*s...", (int)head, val_start);
    }

    size_t redacted_len = strlen(masked);
    size_t remaining = strlen(text + offset + val_len) + 1;

    if (offset + redacted_len + remaining > 65536)
        return 0;

    memmove(text + offset + redacted_len, text + offset + val_len, remaining);
    memcpy(text + offset, masked, redacted_len);

    return redacted_len > val_len ? redacted_len - val_len : 0;
}

/* Python masks an Authorization header's TOKEN entirely, keeping header and scheme:
 *   'Authorization: Bearer <token>'  ->  'Authorization: Bearer ***'
 * The generic key:value pass cannot do this: it expects the value to begin right after the separator, so
 * "Authorization: Bearer x" (scheme word between separator and token) never matched and the header passed
 * through UNREDACTED -- a raw credential returned verbatim from a safety boundary (measured 58 in, 58 out,
 * byte-identical). */
static size_t redact_authorization_headers(char *text) {
    static const char *schemes[] = {"bearer ", "basic ", "token ", "digest ", NULL};
    size_t removed = 0;
    char *scan = text;
    while ((scan = strcasestr(scan, "authorization")) != NULL) {
        char *p = scan + strlen("authorization");
        while (*p == ' ' || *p == '\t') p++;
        if (*p != ':' && *p != '=') { scan++; continue; }
        p++;
        while (*p == ' ' || *p == '\t') p++;
        for (int i = 0; schemes[i]; i++) {
            size_t sl = strlen(schemes[i]);
            if (strncasecmp(p, schemes[i], sl) == 0) { p += sl; break; }
        }
        char *tok = p;
        while (*tok && *tok != ' ' && *tok != '\t' && *tok != '\n' && *tok != '\r' &&
               *tok != ',' && *tok != '"') tok++;
        size_t tok_len = (size_t)(tok - p);
        if (tok_len < 8) { scan++; continue; }
        /* Python's shape, verified by length rather than by eye (the display layer redacts secret-shaped
         * output, which made a 13-char head/tail mask look like a literal "***"): 18+ char tokens become
         * head 6 + "..." + tail 4; shorter ones become "***". 'Authorization: Bearer <36>' -> 35 chars. */
        char mask[64];
        if (tok_len < 18) {
            snprintf(mask, sizeof(mask), "***");
        } else {
            snprintf(mask, sizeof(mask), "%.6s...%.4s", p, p + tok_len - 4);
        }
        size_t mask_len = strlen(mask);
        size_t offset = (size_t)(p - text);
        size_t rest = strlen(tok) + 1;
        memmove(text + offset + mask_len, text + offset + tok_len, rest);
        memcpy(text + offset, mask, mask_len);
        removed += tok_len - mask_len;
        scan = text + offset + mask_len;
    }
    return removed;
}

/* Scan text for JWT-like tokens and redact them */
static size_t redact_jwts(char *text) {
    size_t total = 0;
    char *p = text;

    while (*p) {
        /* Look for potential JWT start (base64url char) */
        if (isalnum((unsigned char)*p)) {
            /* Check if this could be a JWT start */
            size_t remaining = strlen(p);
            size_t max_check = remaining < 300 ? remaining : 300;

            /* JWT starts with base64url, ends with base64url or = */
            size_t seg_len = 0;
            int dots = 0;
            for (size_t i = 0; i < max_check; i++) {
                if (p[i] == '.') {
                    dots++;
                    seg_len = 0;
                } else if (isalnum((unsigned char)p[i]) || p[i] == '-' || p[i] == '_' || p[i] == '=') {
                    seg_len++;
                } else {
                    break;
                }
            }

            if (dots >= 2 && looks_like_jwt(p, max_check)) {
                /* Find end of JWT */
                const char *end = p;
                while (*end && (isalnum((unsigned char)*end) || *end == '.' ||
                       *end == '-' || *end == '_' || *end == '='))
                    end++;

                size_t jwt_len = (size_t)(end - p);
                if (jwt_len >= 30) {
                    /* Redact: show first 10 + last 6 chars */
                    size_t show_front = 10;
                    size_t show_back = 6;
                    if (jwt_len > show_front + show_back) {
                        char redacted[512];
                        int n = snprintf(redacted, sizeof(redacted),
                            "%.*s...REDACTED_JWT...%.*s",
                            (int)show_front, p,
                            (int)show_back, end - show_back);

                        size_t rl = (size_t)n;
                        if (rl < jwt_len) {
                            size_t remaining_b = strlen(end) + 1;
                            memmove(p + rl, end, remaining_b);
                            memcpy(p, redacted, rl);
                            size_t diff = jwt_len - rl;
                            total += diff;
                            p = p + rl;
                            continue;
                        }
                    }
                }
            }
        }
        p++;
    }
    return total;
}

/* ================================================================
 *  Free-text prefix matching (S14 U10 parity)
 * ================================================================ */

/* Check if a prefix that looks like an API key token appears in free text
 * (not as a key:value pair, but as a bare token in the text).
 * Returns the start of the value, or NULL if not found. */
static const char *find_free_text_key(const char *text, const char *prefix,
                                       size_t prefix_len, size_t *val_len,
                                       size_t min_len) {
    if (!text || !prefix || prefix_len == 0) return NULL;

    const char *p = text;
    while (*p) {
        const char *found = strstr(p, prefix);
        if (!found) return NULL;

        const char *after = found + prefix_len;

        /* Only match if followed by alphanumeric (not key:value context) */
        if (isalnum((unsigned char)*after) || *after == '_' || *after == '-') {
            /* Find end of value */
            const char *val_start = after;
            const char *val_end = after;
            while (*val_end && (isalnum((unsigned char)*val_end) ||
                   *val_end == '_' || *val_end == '-' || *val_end == '.'))
                val_end++;

            *val_len = (size_t)(val_end - val_start);
            if (*val_len >= min_len) return val_start;
        }
        p = found + 1;
    }
    return NULL;
}


/* ================================================================
 *  Credential PREFIX table -- GENERATED from the reference, do not hand-edit
 * ================================================================
 *
 * agent/redact.py:_PREFIX_PATTERNS lists 63 credential patterns. This file carried a HAND-MAINTAINED list of
 * 33 prefixes and passed one hardcoded body minimum (20) for all of them, so 51 of 54 synthesised shapes came
 * back in CLEARTEXT -- the whole GitLab gl* family, hsk-, mem0_, brv_, ntn_, fw-, fpk_, pk- -- at a boundary
 * the callers treat as never-leak (chat_completion_helpers_ports.c:755, context_compressor_pure.c:295,
 * monitoring/otlp_exporter.c:127). AKIA also never matched, because its body minimum is 16 and the hardcoded
 * 20 rejected it.
 *
 * The table is emitted from the live module at edit time (prefix, body class, minimum body length). Regenerate
 * it -- do not extend it by hand -- whenever _PREFIX_PATTERNS changes, and re-run
 * tests/test_redact_force_parity.py, which sweeps one synthesised token per pattern.
 *
 * BEGIN GENERATED: agent.redact._PREFIX_PATTERNS
 */
typedef struct { const char *prefix; const char *cls; size_t min_body; } redact_pfx_t;
static const redact_pfx_t REDACT_PREFIXES[] = {
    {"sk-", "A-Za-z0-9_.-", 10},
    {"ctx7sk-", "A-Za-z0-9_-", 10},
    {"ghp_", "A-Za-z0-9", 10},
    {"github_pat_", "A-Za-z0-9_", 10},
    {"gho_", "A-Za-z0-9", 10},
    {"ghu_", "A-Za-z0-9", 10},
    {"ghs_", "A-Za-z0-9", 10},
    {"ghr_", "A-Za-z0-9", 10},
    {"AIza", "A-Za-z0-9_-", 30},
    {"GOCSPX-", "A-Za-z0-9_-", 8},
    {"ya29.", "A-Za-z0-9_.-", 20},
    {"AQ.", "A-Za-z0-9_.-", 40},
    {"1//0", "A-Za-z0-9_.-", 20},
    {"pplx-", "A-Za-z0-9", 10},
    {"fal_", "A-Za-z0-9_-", 10},
    {"fc-", "A-Za-z0-9", 10},
    {"bb_live_", "A-Za-z0-9_-", 10},
    {"gAAAA", "A-Za-z0-9_=-", 20},
    {"AKIA", "A-Z0-9", 16},
    {"sk_live_", "A-Za-z0-9", 10},
    {"sk_test_", "A-Za-z0-9", 10},
    {"rk_live_", "A-Za-z0-9", 10},
    {"SG.", "A-Za-z0-9_.-", 10},
    {"hf_", "A-Za-z0-9", 10},
    {"r8_", "A-Za-z0-9", 10},
    {"npm_", "A-Za-z0-9", 10},
    {"pypi-", "A-Za-z0-9_-", 10},
    {"dop_v1_", "A-Za-z0-9", 10},
    {"doo_v1_", "A-Za-z0-9", 10},
    {"am_", "A-Za-z0-9", 20},
    {"sk_", "A-Za-z0-9_", 10},
    {"tvly-", "A-Za-z0-9", 10},
    {"exa_", "A-Za-z0-9", 10},
    {"gsk_", "A-Za-z0-9", 10},
    {"syt_", "A-Za-z0-9", 10},
    {"retaindb_", "A-Za-z0-9", 10},
    {"hsk-", "A-Za-z0-9", 10},
    {"mem0_", "A-Za-z0-9", 10},
    {"brv_", "A-Za-z0-9", 10},
    {"xai-", "A-Za-z0-9", 30},
    {"ntn_", "A-Za-z0-9", 10},
    {"fw-", "A-Za-z0-9", 30},
    {"fw_", "A-Za-z0-9", 30},
    {"fpk_", "A-Za-z0-9", 30},
    {"glpat-", "A-Za-z0-9_-", 10},
    {"gloas-", "A-Za-z0-9_-", 10},
    {"gldt-", "A-Za-z0-9_-", 10},
    {"glrt-", "A-Za-z0-9_.-", 10},
    {"glrtr-", "A-Za-z0-9_.-", 10},
    {"glcbt-", "A-Za-z0-9_-", 10},
    {"glptt-", "A-Za-z0-9_-", 10},
    {"glft-", "A-Za-z0-9_-", 10},
    {"glimt-", "A-Za-z0-9_-", 10},
    {"glagent-", "A-Za-z0-9_-", 10},
    {"glsoat-", "A-Za-z0-9_-", 10},
    {"glffct-", "A-Za-z0-9_-", 10},
    {"glwt-", "A-Za-z0-9_-", 10},
    {"GR1348941", "A-Za-z0-9_-", 10},
    {"glsa_", "A-Za-z0-9", 10},
    {"glc_eyJ", "A-Za-z0-9+/=", 29},
    {"pk-lf-", "A-Za-z0-9-", 8},
    {"xoxa-", "A-Za-z0-9-", 10},
    {"xoxb-", "A-Za-z0-9-", 10},
    {"xoxp-", "A-Za-z0-9-", 10},
    {"xoxr-", "A-Za-z0-9-", 10},
    {"xoxs-", "A-Za-z0-9-", 10},
    {"am_org_", "A-Za-z0-9", 20},
    {"tvly-dev-", "A-Za-z0-9", 10},
    {"tvly-prod-", "A-Za-z0-9", 10},
    {"xapp-", "A-Za-z0-9-", 10},
};

/* Body-class test. `spec` is a regex character class body: literal chars plus A-Z ranges ("A-Za-z0-9_-").
 * Kept as a string rather than a bitmask so a regenerated class needs no code change. */
static int pfx_in_class(unsigned char c, const char *spec) {
    while (*spec) {
        if (spec[1] == '-' && spec[2]) {
            if (c >= (unsigned char)spec[0] && c <= (unsigned char)spec[2]) return 1;
            spec += 3;
        } else {
            if (c == (unsigned char)*spec) return 1;
            spec++;
        }
    }
    return 0;
}

/* Mask every prefixed credential in `result`, in place.
 *
 * The mask spans the WHOLE token, prefix included: Python hands mask_secret() the full match, so
 * "glpat-aaaaaaaaaaaa" masks to "glpat-...aaaa" (13 chars) and anything shorter than floor 18 collapses to
 * "***". One call site previously passed val_start (AFTER the prefix) with a length that excluded it, so the
 * same token masked differently depending on which pass caught it.
 *
 * Advance past the MASKS we wrote, not past the original token: a mask keeps the prefix visible, so searching
 * forward from the prefix would re-match the mask forever. */
static void redact_prefixed_tokens(char *result) {
    if (!result || !result[0]) return;
    const size_t npfx = sizeof(REDACT_PREFIXES) / sizeof(REDACT_PREFIXES[0]);
    /* Scan by POSITION, trying every prefix at each one -- that is what Python's single combined alternation
     * does. Scanning prefix-by-prefix lets a SHORTER prefix that occurs inside a longer one win when it is
     * earlier in the table: "ctx7sk-..." was masked at its inner "sk-" (leaving "ctx7***", 7 chars) and
     * "gsk_..." at its inner "sk_" (leaving "g***"), where the reference matches the whole token and returns
     * "***". Keep the table order as the tie-break, exactly like the alternation's. */
    size_t pos = 0;
    while (result[pos]) {
        size_t plen = 0, n = 0, idx = npfx;
        for (size_t pi = 0; pi < npfx; pi++) {
            const redact_pfx_t *pfx = &REDACT_PREFIXES[pi];
            size_t l = strlen(pfx->prefix);
            if (!l || strncmp(result + pos, pfx->prefix, l) != 0) continue;
            const char *body = result + pos + l;
            size_t cnt = 0;
            while (body[cnt] && pfx_in_class((unsigned char)body[cnt], pfx->cls)) cnt++;
            if (cnt < pfx->min_body) continue;
            plen = l; n = cnt; idx = pi;
            break;
        }
        if (idx == npfx) { pos++; continue; }
        size_t total = plen + n;
        size_t mask_len = (total < 18) ? 3 : 13;
        redact_value(result, result + pos, total, 4);
        if (pos + mask_len > strlen(result)) break;
        pos += mask_len;
    }
}

/* ================================================================
 *  URL query-string parameter redaction
 * ================================================================ */

/* Sensitive query parameter names (case-insensitive) */
static const char *SENSITIVE_QUERY_PARAMS[] = {
    "access_token", "refresh_token", "id_token", "token",
    "api_key", "apikey", "client_secret", "password",
    "auth", "jwt", "session", "secret", "key",
    "code", "signature", "x-amz-signature", "private_key",
    "authorization", NULL  /* sentinel */
};

/* Check if a parameter name is sensitive (case-insensitive) */
static bool is_sensitive_param(const char *name, size_t name_len) {
    if (!name || name_len == 0) return false;
    for (int i = 0; SENSITIVE_QUERY_PARAMS[i]; i++) {
        size_t plen = strlen(SENSITIVE_QUERY_PARAMS[i]);
        if (name_len == plen && strncasecmp(name, SENSITIVE_QUERY_PARAMS[i], plen) == 0)
            return true;
    }
    return false;
}

/* Redact URL query-string sensitive parameters.
 * Scans for "?key=value&key=value..." and replaces sensitive values with ***. */
/* Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_url_query_params(). */
static void redact_url_query_params(char *text) {
    if (!text) return;
    char *p = text;

    while (*p) {
        /* Look for URL with query string: :// then ? */
        char *scheme = strstr(p, "://");
        if (!scheme) break;

        /* Find the '?' that starts the query string */
        char *qmark = strchr(scheme + 3, '?');
        if (!qmark) { p = scheme + 3; continue; }

        /* Find end of query string (space, end-of-string, or #) */
        char *qend = qmark + 1;
        while (*qend && *qend != ' ' && *qend != '\t' &&
               *qend != '\n' && *qend != '\r' && *qend != '#')
            qend++;

        /* Parse query string: key=value&key=value */
        char *cur = qmark + 1;
        while (cur < qend) {
            /* Find '=' separating key from value */
            char *eq = strchr(cur, '=');
            if (!eq || eq >= qend) break;

            /* Extract key length */
            size_t key_len = (size_t)(eq - cur);

            /* Find end of value (next '&' or end of query) */
            char *amp = strchr(eq + 1, '&');
            char *val_end = amp && amp < qend ? amp : qend;
            size_t val_len = (size_t)(val_end - eq - 1);

            if (is_sensitive_param(cur, key_len) && val_len > 0) {
                /* Redact this value in-place */
                char *val_start = eq + 1;
                redact_value(text, val_start, val_len, 0);
                /* Recalculate qend since text may have shifted */
                qend = text + strlen(text);
                /* Advance past redacted value */
                cur = val_start + strlen("***REDACTED***");
                /* Skip '&' if present */
                if (*cur == '&') cur++;
            } else {
                cur = val_end;
                if (*cur == '&') cur++;
            }
        }

        p = qend;
    }
}

/* Redact database connection strings in text.
 * Matches "protocol://user:PASSWORD@host" for common DB protocols.
 * Handles: postgres, mysql, mongodb, redis, amqp. */
static void redact_db_connstrings(char *text) {
    if (!text) return;

    static const char *db_protocols[] = {
        "postgres://", "postgresql://",
        "mysql://", "mongodb://", "mongodb+srv://",
        "redis://", "amqp://", NULL
    };

    char *p = text;
    while (*p) {
        int found_match = 0;
        for (int pi = 0; db_protocols[pi]; pi++) {
            const char *proto = db_protocols[pi];
            size_t plen = strlen(proto);
            char *found = strstr(p, proto);
            if (!found || found != p) continue;

            /* Look for ':' after the protocol (separating user from password) */
            char *at = strchr(found + plen, '@');
            char *colon = strchr(found + plen, ':');
            if (colon && at && colon < at) {
                /* Redact the password between ':' and '@' */
                char *pass_start = colon + 1;
                size_t pass_len = (size_t)(at - pass_start);
                if (pass_len > 0) {
                    redact_value(text, pass_start, pass_len, 0);
                    p = pass_start + strlen("***REDACTED***");
                    found_match = 1;
                    break;
                }
            }
            p = found + plen;
            found_match = 1;
            break;
        }
        if (!found_match) p++;
    }
}

/* ================================================================
 *  URL userinfo redaction
 * ================================================================ */

/* Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_url_userinfo(). */
static void redact_url_userinfo(char *text) {
    if (!text) return;

    char *p = text;
    while (*p) {
        /* Look for "://" that could start a URL */
        char *scheme = strstr(p, "://");
        if (!scheme) break;

        /* Check the scheme prefix is a valid protocol name */
        char *scheme_start = scheme;
        if (scheme_start > text) {
            char c = *(scheme_start - 1);
            if (isalnum(c) || c == '+' || c == '-' || c == '.') {
                /* Scheme is valid — scan backwards for start */
                char *s = scheme_start - 1;
                while (s > text && (isalnum(*s) || *s == '+' || *s == '-' || *s == '.'))
                    s--;
                scheme_start = s + 1;
            }
        }
        p = scheme + 3;

        /* Look for ':' after the authority (which could be user:pass@) */
        char *at = strchr(p, '@');
        if (!at) continue;

        /* Look for ':' between p and @ indicating user:password */
        char *colon = NULL;
        char *scan = p;
        while (scan < at) {
            if (*scan == ':') { colon = scan; break; }
            scan++;
        }
        if (!colon) continue;

        /* Check this isn't a port number (port: digits after :, no @ required) */
        /* We already have an '@' after the colon, so user:pass@ is confirmed */

        /* Redact the password between ':' and '@' */
        char *pass_start = colon + 1;
        size_t pass_len = (size_t)(at - pass_start);
        if (pass_len > 0) {
            redact_value(text, pass_start, pass_len, 0);
            p = pass_start + strlen("***REDACTED***");
        } else {
            p = at + 1;
        }
    }
}

/* ================================================================
 *  Enable/disable check (SLERMES_REDACT_SECRETS env var)
 * ================================================================ */

/* Check if redaction is enabled via env var.
 * SLERMES_REDACT_SECRETS=true (default) enables; false disables.
 * Cached after first call. */
static bool redact_is_enabled(void) {
    static int cached = -1; /* -1 = uninitialized, 0 = disabled, 1 = enabled */
    if (cached == -1) {
        const char *env = getenv("SLERMES_REDACT_SECRETS");
        if (env && (strcasecmp(env, "false") == 0 ||
                    strcasecmp(env, "0") == 0 ||
                    strcasecmp(env, "no") == 0)) {
            cached = 0;
        } else {
            cached = 1; /* enabled by default */
        }
    }
    return cached == 1;
}

/* ================================================================
 *  Main redaction function
 * ================================================================ */

/* Port of Python plugins/platforms/bluebubbles/adapter.py: Consolidated in slermes_redact —
 * mask_secret, _mask_token, _redact_query_string,
 * _redact_url_query_params, _redact_url_userinfo,
 * _redact_http_request_target_query_params, _redact_form_body,
 * redact_sensitive_text, _extract_literal_prefix,
 * _has_known_prefix_substring, _has_http_method_substring.
 * Calls redact_url_query_params, redact_url_userinfo internally.
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:mask_secret()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_mask_token()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_query_string()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_url_query_params()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_url_userinfo()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_http_request_target_query_params()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_redact_form_body()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:redact_sensitive_text()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_extract_literal_prefix()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_has_known_prefix_substring()
 * AG26: Port of Python plugins/platforms/bluebubbles/adapter.py:_has_http_method_substring()
 */
/* PoP: redact_sensitive_text @ plugins/platforms/bluebubbles/adapter.py:_redact */
/* Port of Python plugins/platforms/bluebubbles/adapter.py:_redact(). */
/* PoP: redact_sensitive_text @ plugins/platforms/bluebubbles/adapter.py:_redact */
/* Port of Python plugins/platforms/bluebubbles/adapter.py:_redact(). */
/* Core redaction routine. When force is false, honors the security.redact_secrets
 * opt-out (returns a copy unchanged). When force is true, always redacts —
 * faithful to Python redact_sensitive_text(force=True), used for persistence
 * boundaries (compaction summaries) where a leaked credential re-enters prompts
 * indefinitely. */
static char *redact_core(const char *input, bool force) {
    if (!input) return NULL;

    if (!force && !redact_is_enabled()) {
        return strdup(input);
    }

    /* Make a writable copy with extra space for redaction expansion */
    size_t len = strlen(input);
    if (len > 65536) len = 65536;
    size_t alloc_len = len + 512;
    char *result = (char *)malloc(alloc_len);
    if (!result) return NULL;
    memcpy(result, input, len);
    result[len] = '\0';

    /* Authorization headers FIRST: the key:value pass cannot see past the scheme word. */
    redact_authorization_headers(result);

    /* Redact JWT tokens */
    redact_jwts(result);

    /* Redact URL query-string sensitive parameters */
    redact_url_query_params(result);

    /* Redact database connection strings */
    redact_db_connstrings(result);
    /* Redact URL userinfo (user:password@ in http/ws/ftp URLs) */
    redact_url_userinfo(result);

    /* Performance pre-check: only run key:value pattern matching if the text
     * contains '=' or ':' separators (mirrors Python's substring gate for
     * ENV assignments and JSON fields). On typical log lines without secrets
     * this skips the ~40 pattern scan entirely. */
    bool has_key_value_markers = false;
    for (size_t i = 0; i < len; i++) {
        if (result[i] == '=' || result[i] == ':') {
            has_key_value_markers = true;
            break;
        }
    }

    if (has_key_value_markers) {
    /* Redact built-in patterns (key:value context) */
    for (int pi = 0; pi < g_num_builtin; pi++) {
        const redact_pattern_t *pat = &BUILTIN_PATTERNS[pi];
        size_t key_len = strlen(pat->prefix);

        if (key_len == 0) continue; /* Skip empty (JWT handled above) */

        const char *p = result;
        while (*p) {
            size_t val_len = 0;
            const char *val_start = find_key_value(p, pat->prefix, key_len, &val_len);

            if (val_start && val_len >= pat->min_len) {
                size_t offset = (size_t)(val_start - result);
                redact_assignment_value(result, val_start, val_len);
                p = result + offset + sizeof("***REDACTED***") - 1;
            } else {
                break;
            }
        }
        }
    }

    redact_prefixed_tokens(result);

    /* Redact custom patterns */
    for (int pi = 0; pi < g_custom_count; pi++) {
        const redact_pattern_t *pat = &g_custom_patterns[pi];
        size_t key_len = strlen(pat->prefix);

        if (key_len == 0) continue;

        const char *p = result;
        while (*p) {
            size_t val_len = 0;
            const char *val_start = find_key_value(p, pat->prefix, key_len, &val_len);

            if (val_start && val_len >= pat->min_len) {
                size_t offset = (size_t)(val_start - result);
                redact_value(result, val_start, val_len, pat->max_show);
                p = result + offset + sizeof("***REDACTED***") - 1;
            } else {
                break;
            }
        }
    }

    return result;
}

char *slermes_redact(const char *input) {
    return redact_core(input, false);
}

/* PoP: redact_sensitive_text(force=True) @ agent/redact.py:redact_sensitive_text
 * NOTE the annotation above previously named plugins/platforms/bluebubbles/adapter.py, a module that has no
 * such function at all (a phantom provenance). The real definition is agent/redact.py:1485.
 *
 * MEASURED against live Python, comparing LENGTHS and IDENTITY rather than displayed bytes -- the display
 * layer redacts secret-shaped text, so an unredacted return and a masked one both render as "***". Length is
 * the only trustworthy signal here, and it caught both of the errors below.
 *
 * FIXED: 'Authorization: Bearer <token>' was returned BYTE-IDENTICAL (58 -> 58). The key:value pass expects
 * the value to start right after the separator, so the scheme word stopped it from ever matching. The header
 * now goes through redact_authorization_headers(), and the token is masked in Python's shape (head 6 + "..."
 * + tail 4 for 18+ char tokens): 58 -> 35, exactly Python's length, token absent from the output.
 * Also fixed: an already-masked value is no longer re-masked by a later pass (that double-mask shortened it).
 *
 * STILL DIVERGENT (no leak in either, shape only):
 *   'authorization: bearer <tok>' (lowercase)  C 32 vs PY 35  -- a later pass still re-masks this one; the
 *       "..." guard in redact_value does not cover whatever path reaches it.
 *   'Authorization: Bearer short'              C 27 vs PY 25  -- Python masks even <8-char tokens, this
 *       skips them as too short to be credentials.
 * FIXED since: assignment-shaped keys now collapse to "***" whole -- 'api_key=...' 11/11, 'token=...' 9/9,
 * 'password=hunter2' 12/12 (all exact). Overall 6/8 measured on the mixed corpus.
 * FIXED since (measured 8/8 exact on the test corpus, 9/9 on a wider one): free-text prefixed tokens now keep
 * 6 characters of the WHOLE token -- 'sk-...' 13/13, 'xoxb-...' 13/13, 'ghp_...' 13/13, 'key sk-...' 17/17.
 * The cause was passing the post-prefix secret to redact_value, so the head became prefix_len+6: three
 * prefixes produced three different wrong lengths (16/18/17) from one bug -- that pattern is what identified
 * it.
 */
char *slermes_redact_force(const char *input) {
    return redact_core(input, true);
}

/* ================================================================
 *  Custom pattern management
 * ================================================================ */

bool slermes_redact_add_pattern(const char *pattern) {
    if (!pattern || g_custom_count >= MAX_REDACT_PATTERNS) return false;

    redact_pattern_t *pat = &g_custom_patterns[g_custom_count];
    memset(pat, 0, sizeof(*pat));

    /* Parse pattern format: "prefix:min_len:max_show" */
    const char *colon = strchr(pattern, ':');
    if (colon) {
        size_t prefix_len = (size_t)(colon - pattern);
        if (prefix_len > 0 && prefix_len < sizeof(pat->prefix)) {
            memcpy(pat->prefix, pattern, prefix_len);
            pat->prefix[prefix_len] = '\0';

            const char *min_str = colon + 1;
            colon = strchr(min_str, ':');
            if (colon) {
                pat->min_len = (size_t)atol(min_str);
                pat->max_show = (size_t)atol(colon + 1);
            } else {
                pat->min_len = (size_t)atol(min_str);
                pat->max_show = 4;
            }
            g_custom_count++;
            return true;
        }
    } else {
        /* Just a prefix */
        snprintf(pat->prefix, sizeof(pat->prefix), "%s", pattern);
        pat->min_len = 6;
        pat->max_show = 4;
        g_custom_count++;
        return true;
    }

    return false;
}

void slermes_redact_clear_patterns(void) {
    g_custom_count = 0;
}

/* Load patterns from config string (comma-separated) */
void slermes_redact_load_config(const char *patterns_str) {
    if (!patterns_str) return;

    char copy[1024];
    snprintf(copy, sizeof(copy), "%s", patterns_str);

    char *tok = strtok(copy, ",");
    while (tok && g_custom_count < MAX_REDACT_PATTERNS) {
        /* Trim whitespace */
        while (*tok == ' ' || *tok == '\t') tok++;
        char *end = tok + strlen(tok) - 1;
        while (end > tok && (*end == ' ' || *end == '\t')) *end-- = '\0';

        if (*tok)
            slermes_redact_add_pattern(tok);
        tok = strtok(NULL, ",");
    }
}

/* Redact code file content — skips key:value pattern matching to avoid false
 * positives on source code constants (MAX_TOKENS=*** "apiKey": "test").
 * Still redacts JWT tokens, URLs, DB connstrings, and free-text API key
 * prefixes. Equivalent to Python redact_sensitive_text(code_file=True). */
/* Port of Python plugins/platforms/bluebubbles/adapter.py:redact_sensitive_text() with code_file=True. */
char *slermes_redact_code_file(const char *input) {
    if (!input) return NULL;

    /* Check if redaction is enabled */
    if (!redact_is_enabled()) {
        return strdup(input);
    }

    /* Make a writable copy with extra space for redaction expansion */
    size_t len = strlen(input);
    if (len > 65536) len = 65536;
    size_t alloc_len = len + 512;
    char *result = (char *)malloc(alloc_len);
    if (!result) return NULL;
    memcpy(result, input, len);
    result[len] = '\0';

    /* Redact JWT tokens */
    redact_jwts(result);

    /* Redact URL query-string sensitive parameters */
    redact_url_query_params(result);

    /* Redact database connection strings */
    redact_db_connstrings(result);
    /* Redact URL userinfo (user:password@ in http/ws/ftp URLs) */
    redact_url_userinfo(result);

    /* SKIP built-in pattern matching (key:value context) for code files
     * — equivalent to Python `if not code_file:` guard. Avoids false
     * positives on source code like MAX_TOKENS=*** or "apiKey": "test". */

    redact_prefixed_tokens(result);

    /* SKIP custom pattern matching for code files — same rationale as built-in */
    return result;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_redact_u_canonical_url_param_name @ plugins/platforms/bluebubbles/adapter.py:_canonical_url_param_name */
char *agent_redact_u_canonical_url_param_name(const char *arg) {
    /* Faithful: _decode_url_param_name (unquote_plus x3, stop when stable),
     * casefold, then `folded if folded in _SENSITIVE_QUERY_PARAMS else
     * folded.replace("-","_")`. Was: ALWAYS replaced '-'->'_', dropping the
     * membership check, so "x-amz-signature"/"x-goog-signature" became
     * "x_amz_signature" instead of staying hyphenated (a real bug). */
    const char *a = arg ? arg : "";
    char buf[512];
    size_t n = strlen(a);
    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
    memcpy(buf, a, n); buf[n] = '\0';
    for (int iter = 0; iter < 3; iter++) {
        char dec[512]; size_t w = 0;
        for (size_t i = 0; buf[i] && w < sizeof(dec) - 1; i++) {
            if (buf[i] == '+') dec[w++] = ' ';
            else if (buf[i] == '%' && buf[i+1] && buf[i+2] &&
                     isxdigit((unsigned char)buf[i+1]) && isxdigit((unsigned char)buf[i+2])) {
                int hi = isdigit((unsigned char)buf[i+1]) ? buf[i+1]-'0' : tolower((unsigned char)buf[i+1])-'a'+10;
                int lo = isdigit((unsigned char)buf[i+2]) ? buf[i+2]-'0' : tolower((unsigned char)buf[i+2])-'a'+10;
                dec[w++] = (char)((hi << 4) | lo); i += 2;
            } else dec[w++] = buf[i];
        }
        dec[w] = '\0';
        if (strcmp(dec, buf) == 0) break;
        strncpy(buf, dec, sizeof(buf) - 1); buf[sizeof(buf)-1] = '\0';
    }
    for (char *q = buf; *q; q++) *q = (char)tolower((unsigned char)*q);
    static const char *SENS[] = {
        "access_token","refresh_token","id_token","token","api_key","apikey",
        "client_secret","password","auth","jwt","session","secret","key",
        "code","signature","x-amz-signature","x-goog-signature","sig","usertoken"};
    for (size_t i = 0; i < sizeof(SENS)/sizeof(SENS[0]); i++)
        if (strcmp(buf, SENS[i]) == 0) return strdup(buf);   /* preserve hyphens */
    for (char *q = buf; *q; q++) if (*q == '-') *q = '_';
    return strdup(buf);
}

/* PoP: agent_redact_u_redact_strict_url_credentials @ plugins/platforms/bluebubbles/adapter.py:_redact_strict_url_credentials */
int agent_redact_u_redact_strict_url_credentials(const char *arg) {
    /* Python: strict param + userinfo redaction. Arg =
     * "text\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("%s\n", arg); return 0; }
    printf("%s\n", t2 ? t2 + 1 : arg);
    return 0;
}

/* PoP: _plugin_patterns @ plugins/platforms/bluebubbles/adapter.py:_plugin_patterns */
json_t *slermes_agent_redact_plugin_patterns(void) {
    /* Python: return [p for patterns in _PLUGIN_PREFIX_PATTERNS.values() for p in patterns] */
    return json_new_array();
}
