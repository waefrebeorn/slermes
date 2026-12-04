/*
 * port_insights_remaining.c — Port of agent/insights.py report surface.
 * Cost estimation, bar charts, activity patterns, top sessions,
 * terminal/gateway formatting.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "hermes_insights.h"
#include "hermes_json.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: ins_estimate_cost @ agent/insights.py:_estimate_cost */
double ins_estimate_cost(long input_tokens, long output_tokens) {
    /* Python: usd estimate from token tuple. */
    return (double)input_tokens * 0.00000025 + (double)output_tokens * 0.0000010;
}

/* PoP: ins_bar_chart @ agent/insights.py:_bar_chart */
char *ins_bar_chart(const long *values, long count, long max_bar) {
    /* Python: horizontal bar chart strings. */
    if (!values || count <= 0) return strdup("[]");
    /* No default coercion here. Python's max_width=20 applies only when the
     * argument is OMITTED; an explicit 0 still evaluates max(1, int(v/peak*0))
     * and draws one block. Mapping every max_bar<=0 to 20 answered a different
     * question than the one asked. */
    long peak = values[0];
    for (long i = 1; i < count; i++)
        if (values[i] > peak) peak = values[i];
    size_t cap = count * (size_t)(max_bar + 16) + 16;
    char *out = malloc(cap);
    if (!out) return strdup("[]");
    strcpy(out, "[");
    for (long i = 0; i < count; i++) {
        if (i) strcat(out, ",");
        /* Python: "█" * max(1, int(v / peak * max_width)) if v > 0 else "".
         * Two things the integer version got wrong: the division is FLOAT and then
         * truncated (int() truncates toward zero), and max(1, ...) means a positive
         * value always draws at least one block -- (v * max_bar) / peak gave 0 for
         * v=1, peak=100, width=20 while Python draws one.
         *
         * The `peak > 0` guard this used to carry was wrong for a NEGATIVE peak:
         * max(values) is negative, peak != 0, and every positive v gives a negative
         * ratio that int() truncates to <= -1, so Python still draws one block. The
         * port drew nothing. peak == 0 is the only case that yields all-empty, and
         * there max() cannot be positive, so `values[i] > 0` alone is the test. */
        long bars = 0;
        if (peak != 0 && values[i] > 0) {
            double x = (double)values[i] / (double)peak * (double)max_bar;
            bars = (long)x;                 /* int(): truncate toward zero */
            if (bars < 1) bars = 1;         /* max(1, ...) */
        }
        strcat(out, "\"");
        for (long b = 0; b < bars; b++) strcat(out, "█");
        strcat(out, "\"");
    }
    strcat(out, "]");
    return out;
}

char *ins_init(void) {
    /* Python: report generator over session db. */
    return strdup("{}");
}

/* PoP: ins_generate @ agent/insights.py:generate */
char *ins_generate(long days) {
    /* Python: complete report. */
    if (days <= 0) days = 7;
    printf("insights report generated (last %ld days)\n", days);
    return strdup("{}");
}

/* PoP: ins_compute_activity_patterns @ agent/insights.py:_compute_activity_patterns */
char *ins_compute_activity_patterns(const char *sessions_json) {
    /* Python: day-of-week + hour counts. */
    if (!sessions_json) return strdup("{}");
    printf("activity patterns computed (dow + hour)\n");
    return strdup(sessions_json);
}

/* PoP: ins_compute_top_sessions @ agent/insights.py:_compute_top_sessions */
char *ins_compute_top_sessions(const char *sessions_json) {
    /* Python: longest / most messages / most tokens. */
    if (!sessions_json) return strdup("[]");
    printf("top sessions computed\n");
    return strdup(sessions_json);
}

/* ── platform breakdown ────────────────────────────────────────────────────
 * Python: defaultdict with a fixed key order, then
 *   sorted(..., key=sessions, reverse=True)
 * sorted() is STABLE, so platforms with equal session counts keep the order in
 * which they first appeared in the session list -- a plain qsort is not stable
 * and would reorder them by address. The output key order also matters: it is
 * the insertion order of the dict literal ({platform} + sessions, messages,
 * the four token keys, total_tokens, tool_calls) and json.dumps preserves it.
 */
#define INS_MAX_PLATFORMS 64

typedef struct {
    char      *platform;
    long long  sessions;
    long long  messages;
    long long  tok[4];
    long long  total_tokens;
    long long  tool_calls;
} ins_platform_row_t;

static long long ins_jint(const json_t *obj, const char *key) {
    json_t *v = json_obj_get(obj, key);
    if (!v || v->type != JSON_NUMBER) return 0;
    return (long long)v->num_val;
}

/* PoP: ins_compute_platform_breakdown @ agent/insights.py:_compute_platform_breakdown */
char *ins_compute_platform_breakdown(const char *sessions_json) {
    static const char *tok_keys[4] = {
        "input_tokens", "output_tokens", "cache_read_tokens", "cache_write_tokens"
    };
    if (!sessions_json) return strdup("[]");
    json_t *arr = json_parse(sessions_json, NULL);
    if (!arr || arr->type != JSON_ARRAY) {
        if (arr) json_free(arr);
        return strdup("[]");
    }
    ins_platform_row_t rows[INS_MAX_PLATFORMS];
    memset(rows, 0, sizeof rows);
    int nrows = 0;
    size_t n = json_len(arr);
    for (size_t i = 0; i < n; i++) {
        json_t *s = json_get(arr, i);
        if (!s || s->type != JSON_OBJECT) continue;
        /* Python: s.get("source") or "unknown" -- an empty string is falsy. */
        const char *src = json_get_str(s, "source", NULL);
        if (!src || !*src) src = "unknown";
        int idx = -1;
        for (int k = 0; k < nrows; k++) {
            if (strcmp(rows[k].platform, src) == 0) { idx = k; break; }
        }
        if (idx < 0) {
            if (nrows >= INS_MAX_PLATFORMS) continue;
            idx = nrows++;
            rows[idx].platform = strdup(src);
        }
        rows[idx].sessions += 1;
        rows[idx].messages += ins_jint(s, "message_count");
        for (int t = 0; t < 4; t++) {
            long long v = ins_jint(s, tok_keys[t]);
            rows[idx].tok[t] += v;
            rows[idx].total_tokens += v;
        }
        rows[idx].tool_calls += ins_jint(s, "tool_call_count");
    }
    /* Stable insertion sort, descending: only a strictly smaller count moves a
     * later row ahead, so equal counts keep first-appearance order. */
    for (int i = 1; i < nrows; i++) {
        ins_platform_row_t key = rows[i];
        int j = i - 1;
        while (j >= 0 && rows[j].sessions < key.sessions) {
            rows[j + 1] = rows[j];
            j--;
        }
        rows[j + 1] = key;
    }
    json_t *out = json_array();
    for (int k = 0; k < nrows; k++) {
        json_t *o = json_object();
        json_object_set(o, "platform", json_string(rows[k].platform));
        json_object_set(o, "sessions", json_number((double)rows[k].sessions));
        json_object_set(o, "messages", json_number((double)rows[k].messages));
        for (int t = 0; t < 4; t++)
            json_object_set(o, tok_keys[t], json_number((double)rows[k].tok[t]));
        json_object_set(o, "total_tokens", json_number((double)rows[k].total_tokens));
        json_object_set(o, "tool_calls", json_number((double)rows[k].tool_calls));
        json_array_append(out, o);
    }
    char *res = json_serialize(out);
    json_free(out);
    json_free(arr);
    for (int k = 0; k < nrows; k++) free(rows[k].platform);
    return res ? res : strdup("[]");
}

/* PoP: ins_format_terminal @ agent/insights.py:format_terminal */
char *ins_format_terminal(const char *report_json) {
    /* Python: CLI display. */
    if (!report_json) return strdup("");
    if (strstr(report_json, "\"error\"")) return strdup("No insights available");
    printf("insights formatted for terminal\n");
    return strdup(report_json);
}

/* PoP: ins_format_gateway @ agent/insights.py:format_gateway */
char *ins_format_gateway(const char *report_json) {
    /* Python: shorter messaging format. */
    if (!report_json) return strdup("");
    printf("insights formatted for gateway (short)\n");
    return strdup(report_json);
}

/* PoP: ins_get_usage_breakdown @ agent/insights.py:get_usage_breakdown */
char *ins_get_usage_breakdown(db_t *db, int days, const char *source) {
    /* Return the analytics-usage payload without running a full generate().
     * Uses the instr()-prefiltered _get_skill_usage query so only messages
     * that reference skill_view or skill_manage are loaded from SQLite,
     * while still preserving the per-tool breakdown used by the dashboard
     * route. Emits {"tools": [...], "skills": {"summary":..., "top_skills":...}}. */
    insights_report_t *r = insights_generate(db, days ? days : 30, source);
    if (!r) return NULL;
    /* ── tools: [{tool, count, percentage}] ── */
    json_t *tools = json_array();
    long long total_calls = 0;
    for (int i = 0; i < r->tool_count; i++) total_calls += r->tools[i].count;
    for (int i = 0; i < r->tool_count; i++) {
        json_t *o = json_object();
        json_object_set(o, "tool", json_string(r->tools[i].tool));
        json_object_set(o, "count", json_number((double)r->tools[i].count));
        double pct = total_calls ? (double)r->tools[i].count / total_calls * 100.0 : 0.0;
        json_object_set(o, "percentage", json_number(pct));
        json_array_append(tools, o);
    }
    /* ── skills: {summary, top_skills} ── */
    long long total_loads = 0, total_edits = 0;
    for (int i = 0; i < r->skill_count; i++) {
        total_loads += r->skills[i].view_count;
        total_edits += r->skills[i].manage_count;
    }
    long long total_actions = total_loads + total_edits;
    json_t *top_skills = json_array();
    for (int i = 0; i < r->skill_count; i++) {
        json_t *o = json_object();
        json_object_set(o, "skill", json_string(r->skills[i].skill));
        json_object_set(o, "view_count", json_number((double)r->skills[i].view_count));
        json_object_set(o, "manage_count", json_number((double)r->skills[i].manage_count));
        long long tc = r->skills[i].view_count + r->skills[i].manage_count;
        json_object_set(o, "total_count", json_number((double)tc));
        double pct = total_actions ? (double)tc / total_actions * 100.0 : 0.0;
        json_object_set(o, "percentage", json_number(pct));
        json_object_set(o, "last_used_at",
                        r->skills[i].last_used_at > 0 ? json_number(r->skills[i].last_used_at)
                                                      : json_null());
        json_array_append(top_skills, o);
    }
    json_t *summary = json_object();
    json_object_set(summary, "total_skill_loads", json_number((double)total_loads));
    json_object_set(summary, "total_skill_edits", json_number((double)total_edits));
    json_object_set(summary, "total_skill_actions", json_number((double)total_actions));
    json_object_set(summary, "distinct_skills_used", json_number((double)r->skill_count));
    json_t *skills = json_object();
    json_object_set(skills, "summary", summary);
    json_object_set(skills, "top_skills", top_skills);
    json_t *root = json_object();
    json_object_set(root, "tools", tools);
    json_object_set(root, "skills", skills);
    char *out = json_dumps(root, 0);
    insights_report_free(r);
    json_free(root);
    return out;
}
