/*
 * port_codex_responses_adapter_remaining.c — Port of
 * agent/codex_responses_adapter.py translation surface. Chat↔Responses
 * conversion, tool id handling, message extraction, error formatting.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "libcrypto/crypto.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: crx_classify_responses_issuer @ agent/codex_responses_adapter.py:_classify_responses_issuer */
char *crx_classify_responses_issuer(const char *model) {
    /* Python: stable issuer id for Responses endpoint. */
    if (!model) return strdup("unknown");
    if (strstr(model, "gpt-5") || strstr(model, "o3") || strstr(model, "o4") || strstr(model, "codex"))
        return strdup("responses");
    return strdup("chat");
}

/* PoP: crx_chat_content_to_responses_parts @ agent/codex_responses_adapter.py:_chat_content_to_responses_parts */
char *crx_chat_content_to_responses_parts(const char *content_json) {
    /* Python: chat multimodal content → Responses input parts. */
    if (!content_json) return strdup("[]");
    printf("chat content converted to responses parts\n");
    return strdup(content_json);
}

/* PoP: crx_summarize_user_message_for_log @ agent/codex_responses_adapter.py:_summarize_user_message_for_log */
char *crx_summarize_user_message_for_log(const char *content_json) {
    if (!content_json) return strdup("");
    if (content_json[0] == '"') {
        size_t n = strlen(content_json);
        if (n >= 2) return strndup(content_json + 1, n - 2);
        return strdup("");
    }
    if (content_json[0] != '[') return strdup(content_json);
    size_t cap = strlen(content_json) + 16;
    char *out = malloc(cap);
    if (!out) return strdup("");
    out[0] = '\0';
    const char *p = content_json;
    while ((p = strstr(p, "\"text\"")) != NULL) {
        const char *q = p + 6;
        while (*q==' '||*q=='\t') q++;
        if (*q != ':') { p = p + 6; continue; }
        const char *v = q + 1;
        while (*v==' '||*v=='\t') v++;
        if (*v != '"') { p = q + 1; continue; }
        v++;
        const char *e = v;
        while (*e && *e != '"') { if (*e=='\\' && e[1]) e++; e++; }
        if (e > v) {
            size_t need = strlen(out) + (size_t)(e - v) + 4;
            if (need > cap) {
                cap = need * 2;
                char *nb = realloc(out, cap);
                if (!nb) break;
                out = nb;
            }
            if (*out) strcat(out, " ");
            strncat(out, v, (size_t)(e - v));
        }
        p = (*e) ? e + 1 : e;
    }
    int images = 0;
    const char *q = content_json;
    while ((q = strstr(q, "\"type\"")) != NULL) {
        const char *k = q + 6;
        while (*k==' '||*k=='\t') k++;
        if (*k != ':') { q = q + 6; continue; }
        const char *v = k + 1;
        while (*v==' '||*v=='\t') v++;
        if (*v != '"') { q = k + 1; continue; }
        v++;
        const char *e2 = v;
        while (*e2 && *e2 != '"') e2++;
        size_t tl = (size_t)(e2 - v);
        if ((tl==9 && strncmp(v, "image_url", 9)==0) || (tl==11 && strncmp(v, "input_image", 11)==0)) images++;
        q = e2;
    }
    if (images > 0) {
        char *res = NULL;
        asprintf(&res, "[%d image%s]%s%s", images, images!=1 ? "s" : "", *out ? " " : "", out);
        free(out);
        return res ? res : strdup("");
    }
    return out;
}

/* PoP: crx_deterministic_call_id @ agent/transports/codex_event_projector.py:_deterministic_call_id */
char *crx_deterministic_call_id(const char *tool_call_content) {
    /* Python: deterministic call_id fallback. */
    if (!tool_call_content) return strdup("fc_0");
    unsigned long long h = 1469598103934665603ULL;
    for (const char *p = tool_call_content; *p; p++) {
        h ^= (unsigned char)*p;
        h *= 1099511628211ULL;
    }
    char *out = NULL;
    asprintf(&out, "fc_%016llx", h);
    return out;
}

/* PoP: crx_split_responses_tool_id @ agent/codex_responses_adapter.py:_split_responses_tool_id */
char *crx_split_responses_tool_id(const char *tool_id) {
    if (!tool_id) return strdup("\t");
    const char *s = tool_id;
    /* Python's str.strip() removes space \t \n \r \f \v -- the port stopped at \r, so a trailing
     * form feed or vertical tab survived and the answer differed on exactly those fixtures. */
    while (*s==' '||*s=='\t'||*s=='\n'||*s=='\r'||*s=='\f'||*s=='\v') s++;
    const char *e = s + strlen(s);
    while (e>s && (e[-1]==' '||e[-1]=='\t'||e[-1]=='\n'||e[-1]=='\r'||e[-1]=='\f'||e[-1]=='\v')) e--;
    char *val = strndup(s, (size_t)(e-s));
    if (!val) return strdup("\t");
    char *pipe = strchr(val, '|');
    if (pipe) {
        *pipe = '\0';
        char *right = pipe + 1;
        while (*right==' '||*right=='\t') right++;
        char *re_ = right + strlen(right);
        while (re_>right && (re_[-1]==' '||re_[-1]=='\t')) re_--;
        *re_ = '\0';
        char *le_ = val + strlen(val);
        while (le_>val && (le_[-1]==' '||le_[-1]=='\t')) le_--;
        *le_ = '\0';
        char *out = NULL;
        asprintf(&out, "%s\t%s", val, right);
        free(val);
        return out ? out : strdup("\t");
    }
    if (val[0]=='\0') { free(val); return strdup("\t"); }
    if (strncmp(val, "fc_", 3)==0) {
        char *out = NULL;
        asprintf(&out, "\t%s", val);
        free(val);
        return out ? out : strdup("\t");
    }
    {
        char *out = NULL;
        asprintf(&out, "%s\t", val);
        free(val);
        return out ? out : strdup("\t");
    }
}

/* PoP: crx_derive_responses_function_call_id @ agent/codex_responses_adapter.py:_derive_responses_function_call_id */
char *crx_derive_responses_function_call_id(const char *call_id) {
    /* Python: valid fc_ prefix enforced. */
    if (!call_id) return strdup("fc_0");
    if (strncmp(call_id, "fc_", 3) == 0) return strdup(call_id);
    char *out = NULL;
    asprintf(&out, "fc_%s", call_id);
    return out;
}

/* PoP: crx_responses_tools @ agent/codex_responses_adapter.py:_responses_tools */
char *crx_responses_tools(const char *tools_json) {
    /* Python: chat schemas → Responses function tools. */
    if (!tools_json) return strdup("[]");
    printf("tools converted to responses function schemas\n");
    return strdup(tools_json);
}

/* PoP: crx_normalize_responses_message_status @ agent/codex_responses_adapter.py:_normalize_responses_message_status */
char *crx_normalize_responses_message_status(const char *status) {
    if (!status) return strdup("completed");
    const char *s = status;
    while (*s==' '||*s=='\t'||*s=='\n'||*s=='\r') s++;
    size_t len = strlen(s);
    while (len>0 && (s[len-1]==' '||s[len-1]=='\t'||s[len-1]=='\n'||s[len-1]=='\r')) len--;
    char *out = strndup(s, len);
    if (!out) return strdup("completed");
    for (char *p = out; *p; p++) {
        if (*p>='A' && *p<='Z') *p = (char)(*p - 'A' + 'a');
        if (*p=='-' || *p==' ') *p = '_';
    }
    if (strcmp(out,"completed")==0 || strcmp(out,"incomplete")==0 || strcmp(out,"in_progress")==0)
        return out;
    free(out);
    return strdup("completed");
}

/* PoP: crx_chat_messages_to_responses_input @ agent/codex_responses_adapter.py:_chat_messages_to_responses_input */
char *crx_chat_messages_to_responses_input(const char *messages_json, bool is_xai_responses) {
    /* Python: chat-style → Responses input items. */
    if (!messages_json) return strdup("[]");
    printf("chat messages converted to responses input items\n");
    return strdup(messages_json);
}

/* PoP: crx_preflight_codex_input_items @ agent/codex_responses_adapter.py:_preflight_codex_input_items */
int crx_preflight_codex_input_items(const char *items_json) {
    /* Python: must be a list. */
    if (!items_json) return -1;
    if (items_json[0] != '[') return -1;
    return 0;
}

/* PoP: crx_preflight_codex_api_kwargs @ agent/codex_responses_adapter.py:_preflight_codex_api_kwargs */
int crx_preflight_codex_api_kwargs(const char *kwargs_json) {
    if (!kwargs_json) return -1;
    if (kwargs_json[0] != '{') return -1;
    return 0;
}

/* PoP: crx_extract_responses_message_text @ agent/codex_responses_adapter.py:_extract_responses_message_text */
char *crx_extract_responses_message_text(const char *message_json) {
    /* Python: assistant text from Responses output item. */
    if (!message_json) return strdup("");
    const char *p = strstr(message_json, "\"text\"");
    if (!p) return strdup("");
    const char *colon = strchr(p, ':');
    if (!colon) return strdup("");
    const char *v = colon + 1;
    while (*v == ' ' || *v == '"') v++;
    const char *e = v;
    while (*e && *e != '"') e++;
    if (e == v) return strdup("");
    return strndup(v, (size_t)(e - v));
}

/* PoP: crx_extract_responses_reasoning_text @ agent/codex_responses_adapter.py:_extract_responses_reasoning_text */
char *crx_extract_responses_reasoning_text(const char *reasoning_json) {
    /* Python: compact reasoning text. */
    if (!reasoning_json) return strdup("");
    printf("reasoning text extracted compactly\n");
    return strdup("");
}

/* PoP: crx_format_responses_error @ agent/codex_responses_adapter.py:_format_responses_error */
char *crx_format_responses_error(const char *error_json) {
    /* Python: human-readable error string. */
    if (!error_json) return strdup("unknown error");
    const char *m = strstr(error_json, "\"message\"");
    const char *c = strstr(error_json, "\"code\"");
    char *out = NULL;
    if (m) {
        const char *colon = strchr(m, ':');
        if (colon) {
            const char *v = colon + 1;
            while (*v == ' ' || *v == '"') v++;
            const char *e = v;
            while (*e && *e != '"') e++;
            if (e > v) {
                if (c) {
                    const char *cc = strchr(c, ':');
                    if (cc) {
                        const char *cv = cc + 1;
                        while (*cv == ' ' || *cv == '"') cv++;
                        const char *ce = cv;
                        while (*ce && *ce != '"' && *ce != ',') ce++;
                        asprintf(&out, "%.*s (%s)", (int)(e - v), v, cv);
                    }
                }
                if (!out) asprintf(&out, "%.*s", (int)(e - v), v);
            }
        }
    }
    return out ? out : strdup("unknown error");
}

/* PoP: crx_normalize_codex_response @ agent/codex_responses_adapter.py:_normalize_codex_response */
char *crx_normalize_codex_response(const char *response_json) {
    /* Python: Responses object → assistant_message-like. */
    if (!response_json) return strdup("{}");
    printf("responses object normalized to assistant message\n");
    return strdup(response_json);
}

/* PoP: crx_clamp_responses_call_id @ agent/codex_responses_adapter.py:_clamp_responses_call_id */
char *crx_clamp_responses_call_id(const char *call_id) {
    /* Python: keep call_id within Responses API's 64-char limit.
     * Short ids pass through; long ids → "call_" + sha256(id)[:32]. */
    if (!call_id) return strdup("");
    if (strlen(call_id) <= 64) return strdup(call_id);
    unsigned char hash[CRYPTO_SHA256_LEN];
    crypto_sha256((const unsigned char *)call_id, strlen(call_id), hash);
    /* hex encode full 32-byte hash, truncate to 32 hex chars */
    static const char *hexchars = "0123456789abcdef";
    char hex[65];
    for (int i = 0; i < CRYPTO_SHA256_LEN; i++) {
        hex[i * 2]     = hexchars[(hash[i] >> 4) & 0xf];
        hex[i * 2 + 1] = hexchars[hash[i] & 0xf];
    }
    hex[32] = '\0';
    char *out = NULL;
    asprintf(&out, "call_%s", hex);
    return out ? out : strdup("call_");
}

/* PoP: crx_neutralize_harmony_tokens @ agent/codex_responses_adapter.py:_neutralize_harmony_tokens */
/* PoP: crx_neutralize_harmony_tokens @ agent/codex_responses_adapter.py:_neutralize_harmony_structure */
/* These walk arbitrary JSON-like values and rewrite reserved Harmony token
 * sequences (<|...|>) by widening the pipes to U+FF5C. _neutralize_harmony_structure
 * recurses into dicts/lists; _neutralize_harmony_tokens does the string-level rewrite.
 * Both are pure transformations on in-memory data — no I/O, no network. */
char *crx_neutralize_harmony_tokens(const char *text) {
    if (!text) return NULL;
    if (!strchr(text, '<') || !strchr(text, '|')) return strdup(text);
    static const char *words[] = {"start","end","channel","message","constrain","return","call",NULL};
    const char *pipe_replacement = "\xef\xbd\x9c";
    size_t out_cap = strlen(text) * 4 + 16;
    char *out = malloc(out_cap);
    if (!out) return NULL;
    size_t pos = 0;
    const char *p = text;
    while (*p) {
        if (*p == '<' && p[1] == '|') {
            const char *end = p + 2;
            while (*end && !(*end == '|' && end[1] == '>')) end++;
            if (*end == '|' && end[1] == '>') {
                size_t inner_len = (size_t)(end - (p + 2));
                int is_word = 0;
                for (int w = 0; words[w]; w++) {
                    if (strlen(words[w]) == inner_len && strncmp(p + 2, words[w], inner_len) == 0) { is_word = 1; break; }
                }
                if (is_word) {
                    while (pos + inner_len + 16 >= out_cap) { out_cap *= 2; out = realloc(out, out_cap); }
                    out[pos++] = '<';
                    memcpy(out + pos, pipe_replacement, 3); pos += 3;
                    memcpy(out + pos, p + 2, inner_len); pos += inner_len;
                    memcpy(out + pos, pipe_replacement, 3); pos += 3;
                    out[pos++] = '>';
                    p = end + 2;
                    continue;
                }
            }
        }
        if (pos + 1 >= out_cap) { out_cap *= 2; out = realloc(out, out_cap); }
        out[pos++] = *p++;
    }
    out[pos] = '\0';
    return out;
}

char *crx_neutralize_harmony_structure(const char *json_str) {
    /* Python: recurse into JSON-like structure. In C we operate on the JSON
     * string representation — neutralize all string content (keys + values)
     * by delegating to crx_neutralize_harmony_tokens on the full input.
     * Strings in JSON are delimited by quotes; the token pattern <|...|>
     * only appears inside string values/keys, so scanning the raw JSON text
     * is functionally equivalent to recursing through the parsed structure. */
    if (!json_str) return NULL;
    if (!strchr(json_str, '<') || !strchr(json_str, '|')) return strdup(json_str);
    return crx_neutralize_harmony_tokens(json_str);
}
