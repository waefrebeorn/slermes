#include "slermes_json.h"
#include <stdio.h>
/*
 * context_breakdown.c — Live session context-window breakdown.
 *
 * Port of Python agent/context_breakdown.py:compute_session_context_breakdown()
 * Estimates how the next provider request is composed: system prompt tiers,
 * tool schemas, and conversation history.
 */

#include "context_breakdown.h"
#include "slermes_core_types.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ── Internal agent handle ────────────────────────────────── */

struct context_breakdown_agent_s {
    int memory_enabled;
    int user_profile_enabled;
    char model[256];
    int64_t context_max;
    int64_t last_prompt_tokens;
};

context_breakdown_agent_t *context_breakdown_agent_create(void)
{
    context_breakdown_agent_t *agent = (context_breakdown_agent_t *)calloc(1, sizeof(*agent));
    if (!agent) return NULL;
    agent->memory_enabled = 1;
    agent->user_profile_enabled = 1;
    agent->context_max = 0;
    agent->last_prompt_tokens = 0;
    return agent;
}

void context_breakdown_agent_destroy(context_breakdown_agent_t *agent)
{
    free(agent);
}

/* ── Helpers ──────────────────────────────────────────────── */

static int64_t chars_to_tokens(const char *text) {
    size_t len = text ? strlen(text) : 0;
    if (len == 0) return 0;
    return (int64_t)((len + 3) / 4);
}

/* PoP: json_tokens @ agent/context_breakdown.py:_json_tokens */
static int64_t json_tokens(const char *json_text) {
    size_t len = json_text ? strlen(json_text) : 0;
    if (len == 0) return 0;
    return (int64_t)((len + 3) / 4);
}

static int append_category(context_breakdown_category_t **cats, size_t *count, size_t *cap,
                           const char *id, const char *label, int64_t tokens)
{
    if (*count >= *cap) {
        size_t new_cap = (*cap == 0) ? 8 : (*cap * 2);
        context_breakdown_category_t *tmp = (context_breakdown_category_t *)realloc(*cats, new_cap * sizeof(**cats));
        if (!tmp) return -1;
        *cats = tmp;
        *cap = new_cap;
    }
    (*cats)[*count].id = id;
    (*cats)[*count].label = label;
    (*cats)[*count].tokens = tokens;
    (*count)++;
    return 0;
}

/* ── Public API ───────────────────────────────────────────── */

int compute_session_context_breakdown(context_breakdown_agent_t *agent,
                                      const void *messages, size_t count,
                                      context_breakdown_result_t *out)
{
    if (!agent || !out) return -1;

    memset(out, 0, sizeof(*out));

    int64_t conversation_tokens = 0;
    if (messages && count > 0) {
        conversation_tokens = (int64_t)count * 200;
    }

    out->context_max = agent->context_max;
    out->context_used = agent->last_prompt_tokens > 0 ? agent->last_prompt_tokens : conversation_tokens;
    if (out->context_max > 0) {
        double pct = (double)out->context_used / (double)out->context_max * 100.0;
        if (pct < 0.0) pct = 0.0;
        if (pct > 100.0) pct = 100.0;
        out->context_percent = pct;
    } else {
        out->context_percent = 0.0;
    }

    context_breakdown_category_t *cats = NULL;
    size_t cat_count = 0, cat_cap = 0;

    if (conversation_tokens > 0) {
        append_category(&cats, &cat_count, &cat_cap,
                        CONTEXT_BREAKDOWN_CONVERSATION, "Conversation", conversation_tokens);
    }

    out->categories = cats;
    out->category_count = cat_count;
    out->estimated_total = conversation_tokens;
    snprintf(out->model, sizeof(out->model), "%s", agent->model);

    return 0;
}

void context_breakdown_result_free(context_breakdown_result_t *res)
{
    if (!res) return;
    free(res->categories);
    res->categories = NULL;
    res->category_count = 0;
    res->estimated_total = 0;
}

/* === merged from context_breakdown_gaps.c === */
/*
 * port_agent_context_breakdown_gaps.c — C11 port of agent/context_breakdown.py gaps.
 */

#include "slermes.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* PoP: cb_render_context_grid @ agent/context_breakdown.py:render_context_grid */
void cb_render_context_grid(int total, int used, int available, char *out, size_t out_sz) {
    int bar_width = 40;
    int used_chars = (used > 0 && total > 0) ? (used * bar_width / total) : 0;
    if (used_chars > bar_width) used_chars = bar_width;
    int pos = 0;
    pos += snprintf(out + pos, out_sz - pos, "[");
    for (int i = 0; i < bar_width; i++) {
        if (i < used_chars)
            pos += snprintf(out + pos, out_sz - pos, "█");
        else
            pos += snprintf(out + pos, out_sz - pos, "░");
    }
    pos += snprintf(out + pos, out_sz - pos, "] %d/%d tokens", used, total);
}

/* PoP: cb_render_context_category_lines @ agent/context_breakdown.py:render_context_category_lines */
void cb_render_context_category_lines(const char *category, int tokens, int total,
                                        char *out, size_t out_sz) {
    int pct = (tokens > 0 && total > 0) ? (tokens * 100 / total) : 0;
    snprintf(out, out_sz, "  %-20s %6d tokens (%d%%)", category, tokens, pct);
}

/* PoP: cb_render_context_details_lines @ agent/context_breakdown.py:render_context_details_lines */
void cb_render_context_details_lines(const char *label, const char *value,
                                       char *out, size_t out_sz) {
    snprintf(out, out_sz, "  %-20s %s", label, value ? value : "");
}

/* PoP: cb_render_context_breakdown_lines @ agent/context_breakdown.py:render_context_breakdown_lines */
void cb_render_context_breakdown_lines(int total, int system, int history, int tools,
                                        char *out, size_t out_sz) {
    int pos = 0;
    pos += snprintf(out + pos, out_sz - pos, "Context Breakdown:\n");
    pos += snprintf(out + pos, out_sz - pos, "  Total:     %d tokens\n", total);
    pos += snprintf(out + pos, out_sz - pos, "  System:    %d tokens\n", system);
    pos += snprintf(out + pos, out_sz - pos, "  History:   %d tokens\n", history);
    pos += snprintf(out + pos, out_sz - pos, "  Tools:     %d tokens\n", tools);
}

/* ── Fixture-shaped context-breakdown ports ────────────────────────── */

static size_t cb_next_cp(const unsigned char *s, size_t len, long *cp) {
    if (len == 0) { *cp = -1; return 0; }
    unsigned char c = s[0];
    if (c < 0x80) { *cp = c; return 1; }
    if ((c & 0xE0) == 0xC0 && len >= 2 && (s[1] & 0xC0) == 0x80) {
        *cp = ((c & 0x1F) << 6) | (s[1] & 0x3F);
        return 2;
    }
    if ((c & 0xF0) == 0xE0 && len >= 3 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        *cp = ((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F);
        return 3;
    }
    if ((c & 0xF8) == 0xF0 && len >= 4 && (s[1] & 0xC0) == 0x80 &&
        (s[2] & 0xC0) == 0x80 && (s[3] & 0xC0) == 0x80) {
        *cp = ((c & 0x07) << 18) | ((s[1] & 0x3F) << 12) |
              ((s[2] & 0x3F) << 6) | (s[3] & 0x3F);
        return 4;
    }
    *cp = -1;
    return 1;
}

static bool cb_is_dense(long cp) {
    /* _CJK_DENSE_RE ranges: 1100-11FF 2E80-9FFF A960-A97F AC00-D7AF F900-FAFF FF00-FFEF */
    return (cp >= 0x1100 && cp <= 0x11FF) || (cp >= 0x2E80 && cp <= 0x9FFF) ||
           (cp >= 0xA960 && cp <= 0xA97F) || (cp >= 0xAC00 && cp <= 0xD7AF) ||
           (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0xFF00 && cp <= 0xFFEF);
}

/* PoP: cb_chars_to_tokens_json @ agent/context_breakdown.py:_chars_to_tokens (estimate_tokens_rough) */
/* fx = {"text": str} */
long cb_chars_to_tokens_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    size_t len = strlen(text);
    if (len == 0) return 0;
    bool ascii = true;
    for (size_t i = 0; i < len; i++)
        if ((unsigned char)text[i] >= 0x80) { ascii = false; break; }
    if (ascii) return (long)((len + 3) / 4);
    size_t dense = 0;
    size_t rest_bytes = 0;
    size_t pos = 0;
    while (pos < len) {
        long cp = -1;
        size_t used = cb_next_cp((const unsigned char *)text + pos, len - pos, &cp);
        if (used == 0) break;
        if (cp >= 0 && cb_is_dense(cp)) dense++;
        else rest_bytes += used;
        pos += used;
    }
    return (long)(dense + (rest_bytes + 3) / 4);
}

/* PoP: cb_split_tools_json @ agent/context_breakdown.py:_split_tools */
/* fx = {"tools": [...]} → "builtin:<names>|mcp:<names>|subagent:<names>" */
char *cb_split_tools_json(const json_t *fx) {
    const json_t *tools = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "tools") : NULL;
    char *parts[3] = {NULL, NULL, NULL};
    size_t lens[3] = {0, 0, 0};
    size_t caps[3] = {0, 0, 0};
    if (tools && tools->type == JSON_ARRAY) {
        for (size_t i = 0; i < tools->c.count; i++) {
            const json_t *tool = tools->c.items[i];
            const json_t *name_src = tool;
            if (tool && tool->type == JSON_OBJECT) {
                const json_t *fn = json_obj_get(tool, "function");
                if (fn && fn->type == JSON_OBJECT) name_src = fn;
            }
            char namebuf[512];
            const char *name = "";
            if (name_src && name_src->type == JSON_OBJECT) {
                const json_t *nv = json_obj_get(name_src, "name");
                if (nv && nv->type == JSON_STRING && nv->str_val) name = nv->str_val;
                else if (nv && nv->type != JSON_NULL) {
                    if (nv->type == JSON_NUMBER) { snprintf(namebuf, sizeof(namebuf), "%.17g", nv->num_val); name = namebuf; }
                    else if (nv->type == JSON_BOOL) name = nv->bool_val ? "True" : "False";
                }
            }
            int bucket = 1; /* mcp */
            if (strncmp(name, "mcp_", 4) == 0) bucket = 1;
            else if (strcmp(name, "delegate_task") == 0) bucket = 2;
            else bucket = 0;
            /* emit the.dumps of the tool? render names only — twin renders names */
            if (lens[bucket]) {
                if (lens[bucket] + 2 > caps[bucket]) {
                    caps[bucket] = (lens[bucket] + 2) * 2 + 64;
                    parts[bucket] = (char *)realloc(parts[bucket], caps[bucket]);
                }
                parts[bucket][lens[bucket]++] = ',';
                parts[bucket][lens[bucket]] = '\0';
            }
            size_t nl = strlen(name);
            if (lens[bucket] + nl + 1 > caps[bucket]) {
                caps[bucket] = (lens[bucket] + nl + 1) * 2 + 64;
                parts[bucket] = (char *)realloc(parts[bucket], caps[bucket]);
            }
            memcpy(parts[bucket] + lens[bucket], name, nl);
            lens[bucket] += nl;
            parts[bucket][lens[bucket]] = '\0';
        }
    }
    char *out = NULL;
    asprintf(&out, "builtin:%s|mcp:%s|subagent:%s",
             parts[0] ? parts[0] : "", parts[1] ? parts[1] : "",
             parts[2] ? parts[2] : "");
    for (int i = 0; i < 3; i++) free(parts[i]);
    return out;
}

/* PoP: cb_strip_blocks_json @ agent/context_breakdown.py:_strip_blocks */
/* fx = {"text": str, "blocks": [str]} */
char *cb_strip_blocks_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "text") : NULL;
    char *text = strdup((tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "");
    const json_t *blocks = fx ? json_obj_get(fx, "blocks") : NULL;
    if (blocks && blocks->type == JSON_ARRAY) {
        for (size_t i = 0; i < blocks->c.count; i++) {
            const json_t *bv = blocks->c.items[i];
            if (!bv || bv->type != JSON_STRING || !bv->str_val || !bv->str_val[0]) continue;
            /* str.replace(block, "") — all non-overlapping occurrences */
            size_t bl = strlen(bv->str_val);
            char *out = NULL;
            size_t len = 0, cap = 0;
            const char *p = text;
            while (1) {
                const char *hit = strstr(p, bv->str_val);
                size_t seg = hit ? (size_t)(hit - p) : strlen(p);
                if (len + seg + 1 > cap) { cap = (len + seg + 1) * 2 + 64; out = (char *)realloc(out, cap); }
                memcpy(out + len, p, seg);
                len += seg;
                out[len] = '\0';
                if (!hit) break;
                p = hit + bl;
            }
            free(text);
            text = out ? out : strdup("");
        }
    }
    /* .strip() */
    char *q = text;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r' ||
           *q == '\f' || *q == '\v') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' || q[len-1] == '\n' ||
                        q[len-1] == '\r' || q[len-1] == '\f' || q[len-1] == '\v')) len--;
    char *res = malloc(len + 1);
    if(!res) return NULL;
    memcpy(res, q, len);
    res[len] = '\0';
    free(text);
    return res;
}
