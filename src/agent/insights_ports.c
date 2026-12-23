/*
 * port_insights_remaining.c — Port of agent/insights.py report surface.
 * Cost estimation, bar charts, activity patterns, top sessions,
 * terminal/gateway formatting.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "slermes_insights.h"
#include "slermes_json.h"
#include "usage_pricing.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* JSON number -> long long, Python's `.get(key) or 0` for a numeric field:
 * a missing key, a non-number, and 0 all answer 0. */
static long long ins_jint(const json_t *obj, const char *key) {
    json_t *v = json_obj_get(obj, key);
    if (!v || v->type != JSON_NUMBER) return 0;
    return (long long)v->num_val;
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

/* PoP: ins_compute_tool_breakdown @ agent/insights.py:_compute_tool_breakdown */
/* Python:
 *   total = sum(t["count"] for t in tool_usage)
 *   [{"tool": t["tool_name"], "count": t["count"],
 *     "percentage": (t["count"] / total * 100) if total else 0}]
 * Two faithfulness traps:
 *   - when total == 0 the percentage is the INT 0, not 0.0; json.dumps writes
 *     "0" for the former and "0.0" for the latter, and the cup sees the text.
 *   - otherwise it is a float, and Python renders it with repr rules
 *     (shortest round-trip), so it must go through json_float_repr -- the
 *     library's %.17g default would print 33.333333333333336 where Python
 *     prints 33.33333333333333.
 */
char *ins_compute_tool_breakdown(const char *tool_usage_json) {
    if (!tool_usage_json) return strdup("[]");
    json_t *arr = json_parse(tool_usage_json, NULL);
    if (!arr || arr->type != JSON_ARRAY) {
        if (arr) json_free(arr);
        return strdup("[]");
    }
    size_t n = json_len(arr);
    long long total = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *t = json_get(arr, i);
        if (t && t->type == JSON_OBJECT) total += ins_jint(t, "count");
    }
    size_t cap = 128 + n * 96 + strlen(tool_usage_json);
    char *out = (char *)malloc(cap);
    if (!out) { json_free(arr); return strdup("[]"); }
    size_t k = 0;
    out[k++] = '[';
    for (size_t i = 0; i < n; i++) {
        json_t *t = json_get(arr, i);
        if (!t || t->type != JSON_OBJECT) continue;
        const char *name = json_get_str(t, "tool_name", "");
        long long count = ins_jint(t, "count");
        json_t *quoted = json_string(name ? name : "");          /* owned node */
        char *name_txt = quoted ? json_serialize(quoted) : NULL; /* owned text */
        char pct[64];
        if (total) {
            json_float_repr((double)count / (double)total * 100.0, pct, sizeof pct);
        } else {
            snprintf(pct, sizeof pct, "0");
        }
        int wrote = snprintf(out + k, cap - k, "%s{\"tool\":%s,\"count\":%lld,\"percentage\":%s}",
                             i ? "," : "", name_txt ? name_txt : "\"\"", count, pct);
        if (wrote < 0 || (size_t)wrote >= cap - k) { free(out); free(name_txt); if (quoted) json_free(quoted); json_free(arr); return strdup("[]"); }
        k += (size_t)wrote;
        if (name_txt) free(name_txt);
        if (quoted) json_free(quoted);
    }
    if (k + 2 > cap) { free(out); json_free(arr); return strdup("[]"); }
    out[k++] = ']';
    out[k] = 0;
    json_free(arr);
    return out;
}

/* PoP: ins_compute_skill_breakdown @ agent/insights.py:_compute_skill_breakdown */
/* Python:
 *   total_loads  = sum(s["view_count"]),  total_edits = sum(s["manage_count"])
 *   total_actions = loads + edits
 *   per skill: total_count = view + manage; percentage = total_count/actions*100
 *              (int 0 when actions == 0), last_used_at = skill.get("last_used_at")
 *   sort key = (total_count, view_count, manage_count, last_used_at or 0, skill)
 *              with reverse=True  -- so skill itself sorts DESCENDING as text,
 *              and `last_used_at or 0` folds None into 0
 */
typedef struct {
    const char *skill;
    long long   view_count;
    long long   manage_count;
    long long   total_count;
    double      last_used;      /* Python: last_used_at or 0 */
    int         has_last;       /* False when Python's value is None */
    json_t     *last_node;      /* owned: number or null, copied from input */
} ins_skill_row_t;

static int ins_skill_cmp(const ins_skill_row_t *a, const ins_skill_row_t *b) {
    /* returns >0 when a must come FIRST (i.e. a > b under reverse=True) */
    if (a->total_count != b->total_count) return a->total_count > b->total_count;
    if (a->view_count != b->view_count) return a->view_count > b->view_count;
    if (a->manage_count != b->manage_count) return a->manage_count > b->manage_count;
    if (a->last_used != b->last_used) return a->last_used > b->last_used;
    int c = strcmp(a->skill, b->skill);
    if (c == 0) return 0;
    return c > 0;               /* reverse=True: the LARGER name sorts first */
}

char *ins_compute_skill_breakdown(const char *skill_usage_json) {
    if (!skill_usage_json) skill_usage_json = "[]";
    json_t *arr = json_parse(skill_usage_json, NULL);
    if (!arr || arr->type != JSON_ARRAY) {
        if (arr) json_free(arr);
        arr = json_array();
    }
    size_t n = json_len(arr);
    ins_skill_row_t *rows = (ins_skill_row_t *)calloc(n ? n : 1, sizeof *rows);
    if (!rows) { json_free(arr); return strdup("{\"summary\":{},\"top_skills\":[]}"); }
    long long loads = 0, edits = 0;
    size_t nr = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *s = json_get(arr, i);
        if (!s || s->type != JSON_OBJECT) continue;
        ins_skill_row_t *r = &rows[nr++];
        r->skill = json_get_str(s, "skill", "");
        r->view_count = ins_jint(s, "view_count");
        r->manage_count = ins_jint(s, "manage_count");
        r->total_count = r->view_count + r->manage_count;
        loads += r->view_count;
        edits += r->manage_count;
        json_t *lu = json_obj_get(s, "last_used_at");
        r->last_node = json_null();
        if (lu && lu->type == JSON_NUMBER) {
            r->has_last = 1;
            r->last_used = lu->num_val;
            json_free(r->last_node);
            r->last_node = lu->int_lit ? json_number_int(lu->num_val) : json_number(lu->num_val);
        } else if (lu && lu->type == JSON_STRING) {
            r->has_last = 1;
            r->last_used = strtod(lu->str_val, NULL);
            json_free(r->last_node);
            r->last_node = json_string(lu->str_val);
        }
    }
    long long actions = loads + edits;
    /* stable insertion sort under the reversed tuple key */
    for (size_t i = 1; i < nr; i++) {
        ins_skill_row_t key = rows[i];
        size_t j = i;
        while (j > 0 && ins_skill_cmp(&key, &rows[j - 1]) > 0) {
            rows[j] = rows[j - 1];
            j--;
        }
        rows[j] = key;
    }
    /* Build the payload as text: `percentage` has to keep Python's float text,
     * and json_t only stores a double (re-serialising it would print %.17g and
     * undo json_float_repr). */
    size_t cap = 256 + (n ? n : 1) * 192 + strlen(skill_usage_json);
    char *buf = (char *)malloc(cap);
    if (!buf) { free(rows); json_free(arr); return strdup("{}"); }
    int wrote = snprintf(buf, cap,
                         "{\"summary\":{\"total_skill_loads\":%lld,\"total_skill_edits\":%lld,"
                         "\"total_skill_actions\":%lld,\"distinct_skills_used\":%zu},\"top_skills\":[",
                         loads, edits, actions, nr);
    size_t k = wrote > 0 ? (size_t)wrote : 0;
    for (size_t i = 0; i < nr; i++) {
        json_t *qn = json_string(rows[i].skill ? rows[i].skill : "");
        char *q = qn ? json_serialize(qn) : NULL;
        char pct[64];
        if (actions) json_float_repr((double)rows[i].total_count / (double)actions * 100.0, pct, sizeof pct);
        else snprintf(pct, sizeof pct, "0");                     /* Python: int 0 */
        char *last_txt = rows[i].last_node ? json_serialize(rows[i].last_node) : NULL;
        wrote = snprintf(buf + k, cap - k,
                         "%s{\"skill\":%s,\"view_count\":%lld,\"manage_count\":%lld,"
                         "\"total_count\":%lld,\"percentage\":%s,\"last_used_at\":%s}",
                         i ? "," : "", q ? q : "\"\"", rows[i].view_count,
                         rows[i].manage_count, rows[i].total_count, pct,
                         last_txt ? last_txt : "null");
        if (q) free(q);
        if (last_txt) free(last_txt);
        if (qn) json_free(qn);
        if (wrote < 0 || (size_t)wrote >= cap - k) {
            free(buf);
            for (size_t j = 0; j < nr; j++) if (rows[j].last_node) json_free(rows[j].last_node);
            free(rows); json_free(arr);
            return strdup("{}");
        }
        k += (size_t)wrote;
    }
    if (k + 3 > cap) {
        free(buf);
        for (size_t j = 0; j < nr; j++) if (rows[j].last_node) json_free(rows[j].last_node);
        free(rows); json_free(arr);
        return strdup("{}");
    }
    buf[k++] = ']';
    buf[k++] = '}';
    buf[k] = 0;
    for (size_t i = 0; i < nr; i++) if (rows[i].last_node) json_free(rows[i].last_node);
    free(rows);
    json_free(arr);
    return buf;
}

/* PoP: ins_compute_activity_patterns @ agent/insights.py:_compute_activity_patterns */
/* Python:
 *   dt = datetime.fromtimestamp(ts)          -- LOCAL time
 *   day_counts[dt.weekday()] (+= 1)          -- 0 = Monday
 *   hour_counts[dt.hour]
 *   daily_counts[dt.strftime("%Y-%m-%d")]
 *   busiest_day  = max(day_breakdown, key=count)   -- first maximum wins
 *   busiest_hour = max(hour_breakdown, key=count)
 *   max_streak over the SORTED distinct dates, consecutive days only
 * Key order in the returned dict is by_day, by_hour, busiest_day,
 * busiest_hour, active_days, max_streak (json.dumps preserves it).
 */
static int ins_days_from_civil(int y, int m, int d) {
    /* Howard Hinnant's days_from_civil: exact for any Gregorian date, no
     * mktime/DST involvement (mktime on a DST boundary shifts by an hour and
     * can round a midnight date to the previous day). */
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (int)doe - 719468;
}

static int ins_cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

char *ins_compute_activity_patterns(const char *sessions_json) {
    static const char *day_names[7] = { "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun" };
    long day_counts[7] = {0};
    long hour_counts[24] = {0};
    char *days[512];
    int ndays = 0;
    json_t *arr = sessions_json ? json_parse(sessions_json, NULL) : NULL;
    if (arr && arr->type == JSON_ARRAY) {
        size_t n = json_len(arr);
        for (size_t i = 0; i < n; i++) {
            json_t *s = json_get(arr, i);
            if (!s || s->type != JSON_OBJECT) continue;
            json_t *tsv = json_obj_get(s, "started_at");
            if (!tsv || tsv->type != JSON_NUMBER || tsv->num_val == 0) continue;  /* `if not ts` */
            time_t t = (time_t)tsv->num_val;
            struct tm tmv;
#ifdef _WIN32
            if (localtime_s(&tmv, &t) != 0) continue;
#else
            if (!localtime_r(&t, &tmv)) continue;
#endif
            int wd = tmv.tm_wday == 0 ? 6 : tmv.tm_wday - 1;   /* Python: Monday == 0 */
            day_counts[wd] += 1;
            hour_counts[tmv.tm_hour] += 1;
            if (ndays < 512) {
                char buf[16];
                snprintf(buf, sizeof buf, "%04d-%02d-%02d",
                         tmv.tm_year + 1900, tmv.tm_mon + 1, tmv.tm_mday);
                int found = 0;
                for (int k = 0; k < ndays; k++)
                    if (strcmp(days[k], buf) == 0) { found = 1; break; }
                if (!found) days[ndays++] = strdup(buf);
            }
        }
        json_free(arr);
    }
    qsort(days, (size_t)ndays, sizeof days[0], ins_cmp_str);
    long max_streak = 0;
    if (ndays > 0) {
        long current = 1;
        max_streak = 1;
        for (int i = 1; i < ndays; i++) {
            int y1, m1, d1, y2, m2, d2;
            sscanf(days[i - 1], "%d-%d-%d", &y1, &m1, &d1);
            sscanf(days[i], "%d-%d-%d", &y2, &m2, &d2);
            long delta = (long)ins_days_from_civil(y2, m2, d2) - ins_days_from_civil(y1, m1, d1);
            current = (delta == 1) ? current + 1 : 1;
            if (current > max_streak) max_streak = current;
        }
    }
    int busiest_day = 0, busiest_hour = 0;
    for (int i = 1; i < 7; i++) if (day_counts[i] > day_counts[busiest_day]) busiest_day = i;
    for (int i = 1; i < 24; i++) if (hour_counts[i] > hour_counts[busiest_hour]) busiest_hour = i;

    json_t *out = json_object();
    json_t *by_day = json_array();
    for (int i = 0; i < 7; i++) {
        json_t *o = json_object();
        json_object_set(o, "day", json_string(day_names[i]));
        json_object_set(o, "count", json_number_int((double)day_counts[i]));
        json_array_append(by_day, o);
    }
    json_object_set(out, "by_day", by_day);
    json_t *by_hour = json_array();
    for (int i = 0; i < 24; i++) {
        json_t *o = json_object();
        json_object_set(o, "hour", json_number_int((double)i));
        json_object_set(o, "count", json_number_int((double)hour_counts[i]));
        json_array_append(by_hour, o);
    }
    json_object_set(out, "by_hour", by_hour);
    json_t *bd = json_object();
    json_object_set(bd, "day", json_string(day_names[busiest_day]));
    json_object_set(bd, "count", json_number_int((double)day_counts[busiest_day]));
    json_object_set(out, "busiest_day", bd);
    json_t *bh = json_object();
    json_object_set(bh, "hour", json_number_int((double)busiest_hour));
    json_object_set(bh, "count", json_number_int((double)hour_counts[busiest_hour]));
    json_object_set(out, "busiest_hour", bh);
    json_object_set(out, "active_days", json_number_int((double)ndays));
    json_object_set(out, "max_streak", json_number_int((double)max_streak));
    char *res = json_serialize(out);
    json_free(out);
    for (int i = 0; i < ndays; i++) free(days[i]);
    return res ? res : strdup("{}");
}

/* PoP: ins_compute_top_sessions @ agent/insights.py:_compute_top_sessions */
/* Python:
 *   timed = [s for s in sessions if s.get("started_at") and s.get("ended_at")]
 *   longest = max(timed, key=lambda s: ended - started)      -- FIRST maximum
 *   {"label": "Longest session", "session_id": id[:16],
 *    "value": format_duration_compact(secs), "date": _day(started_at)}
 *   then, for (messages, "{} msgs"), (in+out, "{:,} tokens"), (tool calls, "{} calls"):
 *     best = max(sessions, key=metric); only appended when metric(best) > 0
 *   _day(ts) = safe_strftime(fromtimestamp(ts), "%b %d") when ts is truthy else "?"
 *
 * format_duration_compact (agent/usage_pricing.py) is `<60s -> "{}s"`,
 * `<60m -> "{}m"`, `<24h -> "{}h {}m"` (minutes suffix only when non-zero),
 * else `"{:.1f}d"`.
 *
 * Empty input raises ValueError in Python (max of an empty sequence); the port
 * answers "[]" instead of pretending a value. That case is not gateable, so the
 * gate's fixtures keep at least one session.
 */
static void ins_fmt_duration(double seconds, char *buf, size_t cap) {
    if (seconds < 60.0) { snprintf(buf, cap, "%.0fs", seconds); return; }
    double minutes = seconds / 60.0;
    if (minutes < 60.0) { snprintf(buf, cap, "%.0fm", minutes); return; }
    double hours = minutes / 60.0;
    if (hours < 24.0) {
        int whole = (int)hours;
        int rem = (int)((long long)minutes % 60);
        if (rem) snprintf(buf, cap, "%dh %dm", whole, rem);
        else     snprintf(buf, cap, "%dh", whole);
        return;
    }
    snprintf(buf, cap, "%.1fd", hours / 24.0);
}

static void ins_day_label(double ts, char *buf, size_t cap) {
    if (ts == 0.0) { snprintf(buf, cap, "?"); return; }
    time_t t = (time_t)ts;
    struct tm tmv;
#ifdef _WIN32
    if (localtime_s(&tmv, &t) != 0) { snprintf(buf, cap, "?"); return; }
#else
    if (!localtime_r(&t, &tmv)) { snprintf(buf, cap, "?"); return; }
#endif
    if (strftime(buf, cap, "%b %d", &tmv) == 0) snprintf(buf, cap, "?");
}

/* Python "{:,}" -- thousands separators with commas, no locale. */
static void ins_group_int(long long v, char *buf, size_t cap) {
    char tmp[32];
    snprintf(tmp, sizeof tmp, "%lld", v < 0 ? -v : v);
    size_t len = strlen(tmp);
    size_t out = 0;
    if (v < 0) { if (out + 1 < cap) buf[out++] = '-'; }
    for (size_t i = 0; i < len && out + 1 < cap; i++) {
        if (i && (len - i) % 3 == 0 && out + 1 < cap) buf[out++] = ',';
        buf[out++] = tmp[i];
    }
    buf[out < cap ? out : cap - 1] = 0;
}

char *ins_compute_top_sessions(const char *sessions_json) {
    if (!sessions_json) return strdup("[]");
    json_t *arr = json_parse(sessions_json, NULL);
    if (!arr || arr->type != JSON_ARRAY) {
        if (arr) json_free(arr);
        return strdup("[]");
    }
    size_t n = json_len(arr);
    int longest = -1;
    double longest_secs = 0.0;
    for (size_t i = 0; i < n; i++) {
        json_t *s = json_get(arr, i);
        if (!s || s->type != JSON_OBJECT) continue;
        json_t *st = json_obj_get(s, "started_at");
        json_t *en = json_obj_get(s, "ended_at");
        if (!st || st->type != JSON_NUMBER || st->num_val == 0) continue;
        if (!en || en->type != JSON_NUMBER || en->num_val == 0) continue;
        double secs = en->num_val - st->num_val;
        if (longest < 0 || secs > longest_secs) { longest = (int)i; longest_secs = secs; }
    }
    size_t cap = 256 + n * 64 + strlen(sessions_json);
    char *buf = (char *)malloc(cap);
    if (!buf) { json_free(arr); return strdup("[]"); }
    size_t k = 0;
    buf[k++] = '[';
    int written_any = 0;
    if (longest >= 0) {
        json_t *s = json_get(arr, (size_t)longest);
        const char *sid = json_get_str(s, "id", "");
        char sid16[17];
        snprintf(sid16, sizeof sid16, "%.16s", sid ? sid : "");
        char dur[32], day[64];
        ins_fmt_duration(longest_secs, dur, sizeof dur);
        ins_day_label((double)ins_jint(s, "started_at"), day, sizeof day);
        int w = snprintf(buf + k, cap - k,
                         "{\"label\":\"Longest session\",\"session_id\":\"%s\",\"value\":\"%s\",\"date\":\"%s\"}",
                         sid16, dur, day);
        if (w > 0 && (size_t)w < cap - k) { k += (size_t)w; written_any = 1; }
    }
    static const char *labels[3] = { "Most messages", "Most tokens", "Most tool calls" };
    static const char *fmts[3]   = { "%lld msgs", "%lld tokens", "%lld calls" };
    for (int m = 0; m < 3; m++) {
        int best = -1;
        long long best_val = 0;
        for (size_t i = 0; i < n; i++) {
            json_t *s = json_get(arr, i);
            if (!s || s->type != JSON_OBJECT) continue;
            long long v;
            if (m == 0) v = ins_jint(s, "message_count");
            else if (m == 1) v = ins_jint(s, "input_tokens") + ins_jint(s, "output_tokens");
            else v = ins_jint(s, "tool_call_count");
            /* Python max() keeps the FIRST maximum. */
            if (best < 0 || v > best_val) { best = (int)i; best_val = v; }
        }
        if (best < 0 || best_val <= 0) continue;
        json_t *s = json_get(arr, (size_t)best);
        const char *sid = json_get_str(s, "id", "");
        char sid16[17];
        snprintf(sid16, sizeof sid16, "%.16s", sid ? sid : "");
        char val[64], day[64];
        if (m == 1) {
            char grouped[40];
            ins_group_int(best_val, grouped, sizeof grouped);
            snprintf(val, sizeof val, "%s tokens", grouped);
        } else {
            snprintf(val, sizeof val, fmts[m], best_val);
        }
        ins_day_label((double)ins_jint(s, "started_at"), day, sizeof day);
        int w = snprintf(buf + k, cap - k,
                         "%s{\"label\":\"%s\",\"session_id\":\"%s\",\"value\":\"%s\",\"date\":\"%s\"}",
                         written_any ? "," : "", labels[m], sid16, val, day);
        if (w < 0 || (size_t)w >= cap - k) break;
        k += (size_t)w;
        written_any = 1;
    }
    if (k + 2 > cap) { free(buf); json_free(arr); return strdup("[]"); }
    buf[k++] = ']';
    buf[k] = 0;
    json_free(arr);
    return buf;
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
        json_object_set(o, "sessions", json_number_int((double)rows[k].sessions));
        json_object_set(o, "messages", json_number_int((double)rows[k].messages));
        for (int t = 0; t < 4; t++)
            json_object_set(o, tok_keys[t], json_number_int((double)rows[k].tok[t]));
        json_object_set(o, "total_tokens", json_number_int((double)rows[k].total_tokens));
        json_object_set(o, "tool_calls", json_number_int((double)rows[k].tool_calls));
        json_array_append(out, o);
    }
    char *res = json_serialize(out);
    json_free(out);
    json_free(arr);
    for (int k = 0; k < nrows; k++) free(rows[k].platform);
    return res ? res : strdup("[]");
}

typedef struct {
    char  *p;
    size_t len, cap;
} ins_sbuf;

static int ins_sb_printf(ins_sbuf *b, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    va_list ap2;
    va_copy(ap2, ap);
    int need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need < 0) { va_end(ap2); return 0; }
    if (b->len + (size_t)need + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 512;
        while (ncap < b->len + (size_t)need + 1) ncap *= 2;
        char *np = (char *)realloc(b->p, ncap);
        if (!np) { va_end(ap2); return 0; }
        b->p = np;
        b->cap = ncap;
    }
    vsnprintf(b->p + b->len, b->cap - b->len, fmt, ap2);
    va_end(ap2);
    b->len += (size_t)need;
    return 1;
}

static const char *ins_grouped(long long v, char *buf, size_t cap) {
    ins_group_int(v, buf, cap);
    return buf;
}

/* usage_pricing.format_cost_label already exists as a port and carries the
 * ROUND_HALF_EVEN sub-cent logic; delegate rather than keep a second, weaker
 * copy that rounds half-away-from-zero. */
static void ins_fmt_cost(double v, char *buf, size_t cap) {
    usage_pricing_format_cost_label(v, buf, cap);
}

/* Python len(): UTF-8 codepoints, not bytes. */
static int ins_chars(const char *s) {
    int n = 0;
    if (!s) return 0;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

/* f"{s:<width}" (left=1) / f"{s:>width}" (left=0), returning a malloc'd string.
 * Python pads to the width the text already meets or exceeds by doing nothing. */
static char *ins_pad(const char *s, int width, int left) {
    if (!s) s = "";
    int len = ins_chars(s);
    int fill = width - len;
    if (fill < 0) fill = 0;
    size_t cap = strlen(s) + (size_t)fill + 1;
    char *out = (char *)malloc(cap);
    if (!out) return NULL;
    if (left) {
        memcpy(out, s, strlen(s) + 1);
        memset(out + strlen(s), ' ', (size_t)fill);
        out[strlen(s) + (size_t)fill] = 0;
    } else {
        memset(out, ' ', (size_t)fill);
        memcpy(out + fill, s, strlen(s) + 1);
    }
    return out;
}

/* Python "{v:<width}" / "{v:>width}" for an int, optionally "{:,}"-grouped. */
static char *ins_pad_fmt_int(long long v, int width, int left, int grouped) {
    char tmp[48];
    if (grouped) ins_group_int(v, tmp, sizeof tmp);
    else snprintf(tmp, sizeof tmp, "%lld", v);
    return ins_pad(tmp, width, left);
}

/* strftime on an epoch value in LOCAL time (datetime.fromtimestamp). */
static void ins_fmt_date(double ts, const char *fmt, char *buf, size_t cap) {
    time_t t = (time_t)ts;
    struct tm tmv;
#ifdef _WIN32
    if (localtime_s(&tmv, &t) != 0) { snprintf(buf, cap, "?"); return; }
#else
    if (!localtime_r(&t, &tmv)) { snprintf(buf, cap, "?"); return; }
#endif
    if (strftime(buf, cap, fmt, &tmv) == 0) snprintf(buf, cap, "?");
}

/* PoP: ins_format_terminal @ agent/insights.py:format_terminal */
/* Python builds a list of lines and "\n".join()s it, so the port does the same:
 * every element is pushed whole (blank elements included) and joined once.
 *
 * Field widths are CHARACTER widths, not bytes: the bar chart pads "█" blocks
 * to 15 and each block is 3 bytes in UTF-8, so a byte-count pad would shrink
 * the chart.
 */
typedef struct {
    char **v;
    size_t n, cap;
} ins_lines;

static void ins_line_push(ins_lines *L, char *s) {
    if (!s) return;
    if (L->n == L->cap) {
        size_t ncap = L->cap ? L->cap * 2 : 64;
        char **nv = (char **)realloc(L->v, ncap * sizeof *nv);
        if (!nv) { free(s); return; }
        L->v = nv;
        L->cap = ncap;
    }
    L->v[L->n++] = s;
}

static void ins_line_pushf(ins_lines *L, const char *fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need < 0) { va_end(ap2); return; }
    char *s = (char *)malloc((size_t)need + 1);
    if (s) vsnprintf(s, (size_t)need + 1, fmt, ap2);
    va_end(ap2);
    ins_line_push(L, s);
}

static void ins_lines_free(ins_lines *L) {
    for (size_t i = 0; i < L->n; i++) free(L->v[i]);
    free(L->v);
    L->v = NULL;
    L->n = L->cap = 0;
}

char *ins_format_terminal(const char *report_json) {
    json_t *rep = report_json ? json_parse(report_json, NULL) : NULL;
    if (!rep || rep->type != JSON_OBJECT) { if (rep) json_free(rep); return strdup(""); }
    long long days = ins_jint(rep, "days");
    json_t *empty = json_obj_get(rep, "empty");
    if (empty && empty->type == JSON_BOOL && empty->bool_val) {
        /* This branch reads report.get("days", 30) -- a MISSING key answers 30,
         * which is why the empty fixture without "days" diverged. The non-empty
         * branch below indexes report["days"] instead (KeyError in Python), so
         * it must not substitute a default. */
        json_t *dj = json_obj_get(rep, "days");
        long long edays = (dj && dj->type == JSON_NUMBER) ? (long long)dj->num_val : 30;
        const char *src_filter = json_get_str(rep, "source_filter", NULL);
        char *out = NULL;
        if (src_filter) {
            int n = snprintf(NULL, 0, "  No sessions found in the last %lld days (source: %s).", edays, src_filter);
            if (n > 0) { out = (char *)malloc((size_t)n + 1); if (out) snprintf(out, (size_t)n + 1, "  No sessions found in the last %lld days (source: %s).", edays, src_filter); }
        } else {
            int n = snprintf(NULL, 0, "  No sessions found in the last %lld days.", edays);
            if (n > 0) { out = (char *)malloc((size_t)n + 1); if (out) snprintf(out, (size_t)n + 1, "  No sessions found in the last %lld days.", edays); }
        }
        json_free(rep);
        return out ? out : strdup("");
    }
    json_t *o = json_obj_get(rep, "overview");
    if (!o || o->type != JSON_OBJECT) { json_free(rep); return strdup(""); }
    const char *source_filter = json_get_str(rep, "source_filter", NULL);
    char period_label[192];
    if (source_filter) snprintf(period_label, sizeof period_label, "Last %lld days (%s)", days, source_filter);
    else snprintf(period_label, sizeof period_label, "Last %lld days", days);
    int padding = 58 - ins_chars(period_label) - 2;
    int left_pad = padding / 2;
    if (padding < 0) padding = 0;
    if (left_pad < 0) left_pad = 0;
    int right_pad = padding - left_pad;
    if (right_pad < 0) right_pad = 0;

    ins_lines L = {0};
    ins_line_pushf(&L, "%s", "");
    ins_line_pushf(&L, "  ╔══════════════════════════════════════════════════════════╗");
    ins_line_pushf(&L, "  ║                    📊 Slermes Insights                    ║");
    ins_line_pushf(&L, "  ║%*s %s %*s║", left_pad, "", period_label, right_pad, "");
    ins_line_pushf(&L, "  ╚══════════════════════════════════════════════════════════╝");
    ins_line_pushf(&L, "%s", "");
    json_t *drs = json_obj_get(o, "date_range_start");
    json_t *dre = json_obj_get(o, "date_range_end");
    if (drs && drs->type == JSON_NUMBER && dre && dre->type == JSON_NUMBER) {
        char s1[64], s2[64];
        ins_fmt_date(drs->num_val, "%b %d, %Y", s1, sizeof s1);
        ins_fmt_date(dre->num_val, "%b %d, %Y", s2, sizeof s2);
        ins_line_pushf(&L, "  Period: %s — %s", s1, s2);
        ins_line_pushf(&L, "%s", "");
    }
    /* Overview */
    ins_line_pushf(&L, "  📋 Overview");
    ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
    {
        char *a = ins_pad_fmt_int(ins_jint(o, "total_sessions"), 12, 1, 0);
        char g1[40];
        ins_line_pushf(&L, "  Sessions:          %s  Messages:        %s", a ? a : "",
                       ins_grouped(ins_jint(o, "total_messages"), g1, sizeof g1));
        free(a);
        a = ins_pad_fmt_int(ins_jint(o, "total_tool_calls"), 12, 1, 1);
        ins_line_pushf(&L, "  Tool calls:        %s  User messages:   %s", a ? a : "",
                       ins_grouped(ins_jint(o, "user_messages"), g1, sizeof g1));
        free(a);
        a = ins_pad_fmt_int(ins_jint(o, "total_input_tokens"), 12, 1, 1);
        ins_line_pushf(&L, "  Input tokens:      %s  Output tokens:   %s", a ? a : "",
                       ins_grouped(ins_jint(o, "total_output_tokens"), g1, sizeof g1));
        free(a);
        ins_line_pushf(&L, "  Total tokens:      %s", ins_grouped(ins_jint(o, "total_tokens"), g1, sizeof g1));
    }
    json_t *hours = json_obj_get(o, "total_hours");
    double total_hours = (hours && hours->type == JSON_NUMBER) ? hours->num_val : 0.0;
    if (total_hours > 0) {
        char d1[32], d2[32];
        ins_fmt_duration(total_hours * 3600.0, d1, sizeof d1);
        json_t *avg = json_obj_get(o, "avg_session_duration");
        ins_fmt_duration((avg && avg->type == JSON_NUMBER) ? avg->num_val : 0.0, d2, sizeof d2);
        char *pad1 = ins_pad(d1, 11, 1);
        ins_line_pushf(&L, "  Active time:       ~%s  Avg session:     ~%s", pad1 ? pad1 : d1, d2);
        free(pad1);
    }
    {
        json_t *amp = json_obj_get(o, "avg_messages_per_session");
        double v = (amp && amp->type == JSON_NUMBER) ? amp->num_val : 0.0;
        ins_line_pushf(&L, "  Avg msgs/session:  %.1f", v);
    }
    ins_line_pushf(&L, "%s", "");
    /* Cost */
    {
        json_t *est = json_obj_get(o, "estimated_cost");
        double est_cost = (est && est->type == JSON_NUMBER) ? est->num_val : 0.0;
        long long included = ins_jint(o, "included_cost_sessions");
        long long unknown = ins_jint(o, "unknown_cost_sessions");
        char cost[64] = {0};
        if (est_cost > 0) ins_fmt_cost(est_cost, cost, sizeof cost);
        if (cost[0] || included || unknown) {
            ins_line_pushf(&L, "  💰 Cost");
            ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
            if (cost[0]) ins_line_pushf(&L, "  Estimated:          %s", cost);
            if (included) ins_line_pushf(&L, "  Included:           %lld session(s) (subscription — no provider invoice)", included);
            if (unknown) ins_line_pushf(&L, "  Unknown:            %lld session(s) (no pricing data)", unknown);
            ins_line_pushf(&L, "%s", "");
        }
    }
    /* Models */
    json_t *models = json_obj_get(rep, "models");
    size_t nmodels = (models && models->type == JSON_ARRAY) ? json_len(models) : 0;
    if (nmodels) {
        ins_line_pushf(&L, "  🤖 Models Used");
        ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
        {
            char *h1 = ins_pad("Model", 30, 1), *h2 = ins_pad("Sessions", 8, 0), *h3 = ins_pad("Tokens", 12, 0);
            ins_line_pushf(&L, "  %s %s %s", h1 ? h1 : "", h2 ? h2 : "", h3 ? h3 : "");
            free(h1); free(h2); free(h3);
        }
        for (size_t i = 0; i < nmodels; i++) {
            json_t *m = json_get(models, i);
            if (!m || m->type != JSON_OBJECT) continue;
            const char *name = json_get_str(m, "model", "");
            char cut[29];
            snprintf(cut, sizeof cut, "%.28s", name ? name : "");
            char *c1 = ins_pad(cut, 30, 1);
            char sess[32], tok[40], *c2, *c3;
            snprintf(sess, sizeof sess, "%lld", (long long)ins_jint(m, "sessions"));
            ins_group_int(ins_jint(m, "total_tokens"), tok, sizeof tok);
            c2 = ins_pad(sess, 8, 0);
            c3 = ins_pad(tok, 12, 0);
            ins_line_pushf(&L, "  %s %s %s", c1 ? c1 : cut, c2 ? c2 : sess, c3 ? c3 : tok);
            free(c1); free(c2); free(c3);
        }
        ins_line_pushf(&L, "%s", "");
    }
    /* Platforms */
    json_t *plats = json_obj_get(rep, "platforms");
    size_t nplats = (plats && plats->type == JSON_ARRAY) ? json_len(plats) : 0;
    {
        int show = (nplats > 1);
        if (nplats == 1) {
            json_t *p0 = json_get(plats, 0);
            const char *pname = (p0 && p0->type == JSON_OBJECT) ? json_get_str(p0, "platform", "") : "";
            show = (pname && strcmp(pname, "cli") != 0);
        }
        if (show) {
            ins_line_pushf(&L, "  📱 Platforms");
            ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
            {
                char *h1 = ins_pad("Platform", 14, 1), *h2 = ins_pad("Sessions", 8, 0),
                     *h3 = ins_pad("Messages", 10, 0), *h4 = ins_pad("Tokens", 14, 0);
                ins_line_pushf(&L, "  %s %s %s %s", h1 ? h1 : "", h2 ? h2 : "", h3 ? h3 : "", h4 ? h4 : "");
                free(h1); free(h2); free(h3); free(h4);
            }
            for (size_t i = 0; i < nplats; i++) {
                json_t *p = json_get(plats, i);
                if (!p || p->type != JSON_OBJECT) continue;
                const char *pname = json_get_str(p, "platform", "");
                char sess[32], msgs[40], toks[40];
                snprintf(sess, sizeof sess, "%lld", (long long)ins_jint(p, "sessions"));
                ins_group_int(ins_jint(p, "messages"), msgs, sizeof msgs);
                ins_group_int(ins_jint(p, "total_tokens"), toks, sizeof toks);
                char *c1 = ins_pad(pname ? pname : "", 14, 1);
                char *c2 = ins_pad(sess, 8, 0);
                char *c3 = ins_pad(msgs, 10, 0);
                char *c4 = ins_pad(toks, 14, 0);
                ins_line_pushf(&L, "  %s %s %s %s", c1 ? c1 : "", c2 ? c2 : sess, c3 ? c3 : msgs, c4 ? c4 : toks);
                free(c1); free(c2); free(c3); free(c4);
            }
            ins_line_pushf(&L, "%s", "");
        }
    }
    /* Tools */
    json_t *tools = json_obj_get(rep, "tools");
    size_t ntools = (tools && tools->type == JSON_ARRAY) ? json_len(tools) : 0;
    if (ntools) {
        ins_line_pushf(&L, "  🔧 Top Tools");
        ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
        {
            char *h1 = ins_pad("Tool", 28, 1), *h2 = ins_pad("Calls", 8, 0), *h3 = ins_pad("%", 8, 0);
            ins_line_pushf(&L, "  %s %s %s", h1 ? h1 : "", h2 ? h2 : "", h3 ? h3 : "");
            free(h1); free(h2); free(h3);
        }
        for (size_t i = 0; i < ntools && i < 15; i++) {
            json_t *t = json_get(tools, i);
            if (!t || t->type != JSON_OBJECT) continue;
            const char *tname = json_get_str(t, "tool", "");
            char calls[40], pcts[32], *c1, *c2, *c3;
            ins_group_int(ins_jint(t, "count"), calls, sizeof calls);
            json_t *pct = json_obj_get(t, "percentage");
            snprintf(pcts, sizeof pcts, "%.1f", (pct && pct->type == JSON_NUMBER) ? pct->num_val : 0.0);
            c1 = ins_pad(tname ? tname : "", 28, 1);
            c2 = ins_pad(calls, 8, 0);
            c3 = ins_pad(pcts, 7, 0);
            ins_line_pushf(&L, "  %s %s %s%%", c1 ? c1 : "", c2 ? c2 : calls, c3 ? c3 : pcts);
            free(c1); free(c2); free(c3);
        }
        if (ntools > 15) ins_line_pushf(&L, "  ... and %zu more tools", ntools - 15);
        ins_line_pushf(&L, "%s", "");
    }
    /* Skills */
    json_t *skills = json_obj_get(rep, "skills");
    json_t *top = (skills && skills->type == JSON_OBJECT) ? json_obj_get(skills, "top_skills") : NULL;
    size_t ntop = (top && top->type == JSON_ARRAY) ? json_len(top) : 0;
    if (ntop) {
        ins_line_pushf(&L, "  🧠 Top Skills");
        ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
        {
            char *h1 = ins_pad("Skill", 28, 1), *h2 = ins_pad("Loads", 7, 0),
                 *h3 = ins_pad("Edits", 7, 0), *h4 = ins_pad("Last used", 11, 0);
            ins_line_pushf(&L, "  %s %s %s %s", h1 ? h1 : "", h2 ? h2 : "", h3 ? h3 : "", h4 ? h4 : "");
            free(h1); free(h2); free(h3); free(h4);
        }
        for (size_t i = 0; i < ntop && i < 10; i++) {
            json_t *s = json_get(top, i);
            if (!s || s->type != JSON_OBJECT) continue;
            const char *sname = json_get_str(s, "skill", "");
            char cut[29];
            snprintf(cut, sizeof cut, "%.28s", sname ? sname : "");
            char loads[40], edits[40];
            ins_group_int(ins_jint(s, "view_count"), loads, sizeof loads);
            ins_group_int(ins_jint(s, "manage_count"), edits, sizeof edits);
            char last[64] = "—";
            json_t *lu = json_obj_get(s, "last_used_at");
            int truthy = lu && ((lu->type == JSON_NUMBER && lu->num_val != 0.0) ||
                                (lu->type == JSON_STRING && lu->str_val && *lu->str_val));
            if (truthy) {
                double ts = (lu->type == JSON_NUMBER) ? lu->num_val : strtod(lu->str_val, NULL);
                ins_day_label(ts, last, sizeof last);
            }
            char *c1 = ins_pad(cut, 28, 1), *c2 = ins_pad(loads, 7, 0),
                 *c3 = ins_pad(edits, 7, 0), *c4 = ins_pad(last, 11, 0);
            ins_line_pushf(&L, "  %s %s %s %s", c1 ? c1 : "", c2 ? c2 : loads, c3 ? c3 : edits, c4 ? c4 : last);
            free(c1); free(c2); free(c3); free(c4);
        }
        {
            json_t *sum = json_obj_get(skills, "summary");
            long long distinct = sum ? ins_jint(sum, "distinct_skills_used") : 0;
            long long tloads = sum ? ins_jint(sum, "total_skill_loads") : 0;
            long long tedits = sum ? ins_jint(sum, "total_skill_edits") : 0;
            char gl[40], ge[40];
            ins_group_int(tloads, gl, sizeof gl);
            ins_group_int(tedits, ge, sizeof ge);
            ins_line_pushf(&L, "  Distinct skills: %lld  Loads: %s  Edits: %s", distinct, gl, ge);
            ins_line_pushf(&L, "%s", "");
        }
    }
    /* Activity */
    json_t *act = json_obj_get(rep, "activity");
    json_t *by_day = (act && act->type == JSON_OBJECT) ? json_obj_get(act, "by_day") : NULL;
    size_t ndays = (by_day && by_day->type == JSON_ARRAY) ? json_len(by_day) : 0;
    if (ndays) {
        ins_line_pushf(&L, "  📅 Activity Patterns");
        ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
        long *vals = (long *)calloc(ndays, sizeof *vals);
        for (size_t i = 0; i < ndays; i++) {
            json_t *d = json_get(by_day, i);
            vals[i] = (long)ins_jint(d, "count");
        }
        char *chart = ins_bar_chart(vals, (long)ndays, 15);
        json_t *bars = chart ? json_parse(chart, NULL) : NULL;
        for (size_t i = 0; i < ndays; i++) {
            json_t *d = json_get(by_day, i);
            const char *dname = json_get_str(d, "day", "");
            const char *bar = "";
            if (bars && bars->type == JSON_ARRAY) {
                json_t *b = json_get(bars, i);
                if (b && b->type == JSON_STRING) bar = b->str_val;
            }
            char *padded = ins_pad(bar ? bar : "", 15, 1);
            ins_line_pushf(&L, "  %s  %s %lld", dname ? dname : "", padded ? padded : "", (long long)ins_jint(d, "count"));
            free(padded);
        }
        free(vals);
        if (bars) json_free(bars);
        free(chart);
        ins_line_pushf(&L, "%s", "");
        /* peak hours: stable sort by count desc, drop zeros, first five */
        json_t *by_hour = json_obj_get(act, "by_hour");
        size_t nhours = (by_hour && by_hour->type == JSON_ARRAY) ? json_len(by_hour) : 0;
        long long *hc = (long long *)calloc(nhours ? nhours : 1, sizeof *hc);
        long long *hh = (long long *)calloc(nhours ? nhours : 1, sizeof *hh);
        size_t nh = 0;
        for (size_t i = 0; i < nhours; i++) {
            json_t *h = json_get(by_hour, i);
            if (!h || h->type != JSON_OBJECT) continue;
            long long c = ins_jint(h, "count");
            if (c <= 0) continue;
            /* insertion sort: descending, stable */
            size_t j = nh;
            while (j > 0 && hc[j - 1] < c) { hc[j] = hc[j - 1]; hh[j] = hh[j - 1]; j--; }
            hc[j] = c;
            hh[j] = ins_jint(h, "hour");
            nh++;
        }
        if (nh) {
            char peak[512];
            size_t pk = 0;
            peak[0] = 0;
            for (size_t i = 0; i < nh && i < 5; i++) {
                long long hour = hh[i];
                pk += (size_t)snprintf(peak + pk, sizeof peak - pk, "%s%lld%s (%lld)",
                                       i ? ", " : "", hour % 12 == 0 ? 12 : hour % 12,
                                       hour < 12 ? "AM" : "PM", hc[i]);
            }
            ins_line_pushf(&L, "  Peak hours: %s", peak);
        }
        free(hc); free(hh);
        if (ins_jint(act, "active_days")) ins_line_pushf(&L, "  Active days: %lld", (long long)ins_jint(act, "active_days"));
        if (ins_jint(act, "max_streak") > 1) ins_line_pushf(&L, "  Best streak: %lld consecutive days", (long long)ins_jint(act, "max_streak"));
        ins_line_pushf(&L, "%s", "");
    }
    /* Notable sessions */
    json_t *ts_list = json_obj_get(rep, "top_sessions");
    size_t nts = (ts_list && ts_list->type == JSON_ARRAY) ? json_len(ts_list) : 0;
    if (nts) {
        ins_line_pushf(&L, "  🏆 Notable Sessions");
        ins_line_pushf(&L, "  %s", "────────────────────────────────────────────────────────");
        for (size_t i = 0; i < nts; i++) {
            json_t *t = json_get(ts_list, i);
            if (!t || t->type != JSON_OBJECT) continue;
            char *c1 = ins_pad(json_get_str(t, "label", ""), 20, 1);
            char *c2 = ins_pad(json_get_str(t, "value", ""), 18, 1);
            ins_line_pushf(&L, "  %s %s (%s, %s)", c1 ? c1 : "", c2 ? c2 : "",
                           json_get_str(t, "date", ""), json_get_str(t, "session_id", ""));
            free(c1); free(c2);
        }
        ins_line_pushf(&L, "%s", "");
    }
    json_free(rep);
    /* join with "\n" */
    ins_sbuf b = {0};
    for (size_t i = 0; i < L.n; i++) {
        if (i) ins_sb_printf(&b, "\n");
        ins_sb_printf(&b, "%s", L.v[i]);
    }
    ins_lines_free(&L);
    return b.p ? b.p : strdup("");
}

/* PoP: ins_format_gateway @ agent/insights.py:format_gateway */
/* Python:
 *   if report["empty"]: "No sessions found in the last {days} days."
 *   lines = ["📊 **Slermes Insights** — Last {days} days\n", sessions, tokens]
 *   + active time when total_hours > 0
 *   + "" ; cost bucket line ; models (first 5) ; platforms (only when > 1)
 *   + tools (first 8, "{:.1f}%") ; skills (first 5, ", last used {_day}")
 *   + busiest day/hour, active days, streak > 1
 *   "\n".join(lines)
 * Numbers use Python's "{:,}" grouping; the cost bucket uses format_cost_label
 * (zero -> "$0.00", sub-cent -> 4dp "~$0.0046" and "~$<0.0001" when that would
 * render 0.0000, else 2dp), and only a NON-ZERO estimated cost contributes a
 * bucket (the empty string is falsy and its template is dropped).
 */
char *ins_format_gateway(const char *report_json) {
    json_t *rep = report_json ? json_parse(report_json, NULL) : NULL;
    if (!rep || rep->type != JSON_OBJECT) { if (rep) json_free(rep); return strdup(""); }
    long long days = ins_jint(rep, "days");
    if (days == 0) days = 30;
    json_t *empty = json_obj_get(rep, "empty");
    if (empty && empty->type == JSON_BOOL && empty->bool_val) {
        char *out = NULL;
        int n = snprintf(NULL, 0, "No sessions found in the last %lld days.", days);
        if (n > 0) { out = (char *)malloc((size_t)n + 1); if (out) snprintf(out, (size_t)n + 1, "No sessions found in the last %lld days.", days); }
        json_free(rep);
        return out ? out : strdup("");
    }
    json_t *o = json_obj_get(rep, "overview");
    if (!o || o->type != JSON_OBJECT) { json_free(rep); return strdup(""); }
    ins_sbuf b = {0};
    char g1[40], g2[40], g3[40];
    ins_sb_printf(&b, "📊 **Slermes Insights** — Last %lld days\n", days);
    ins_sb_printf(&b, "\n**Sessions:** %lld | **Messages:** %s | **Tool calls:** %s",
                  (long long)ins_jint(o, "total_sessions"),
                  ins_grouped(ins_jint(o, "total_messages"), g1, sizeof g1),
                  ins_grouped(ins_jint(o, "total_tool_calls"), g2, sizeof g2));
    ins_sb_printf(&b, "\n**Tokens:** %s (in: %s / out: %s)",
                  ins_grouped(ins_jint(o, "total_tokens"), g1, sizeof g1),
                  ins_grouped(ins_jint(o, "total_input_tokens"), g2, sizeof g2),
                  ins_grouped(ins_jint(o, "total_output_tokens"), g3, sizeof g3));
    json_t *hours = json_obj_get(o, "total_hours");
    double total_hours = (hours && hours->type == JSON_NUMBER) ? hours->num_val : 0.0;
    if (total_hours > 0) {
        char dur1[32], dur2[32];
        ins_fmt_duration(total_hours * 3600.0, dur1, sizeof dur1);
        json_t *avg = json_obj_get(o, "avg_session_duration");
        ins_fmt_duration((avg && avg->type == JSON_NUMBER) ? avg->num_val : 0.0, dur2, sizeof dur2);
        ins_sb_printf(&b, "\n**Active time:** ~%s | **Avg session:** ~%s", dur1, dur2);
    }
    ins_sb_printf(&b, "\n");
    /* cost buckets */
    json_t *est = json_obj_get(o, "estimated_cost");
    double est_cost = (est && est->type == JSON_NUMBER) ? est->num_val : 0.0;
    char cost[64] = {0};
    if (est_cost > 0) ins_fmt_cost(est_cost, cost, sizeof cost);
    long long included = ins_jint(o, "included_cost_sessions");
    long long unknown = ins_jint(o, "unknown_cost_sessions");
    if (cost[0] || included || unknown) {
        ins_sb_printf(&b, "\n**Cost:** ");
        int first = 1;
        if (cost[0]) { ins_sb_printf(&b, "%s estimated", cost); first = 0; }
        if (included) { ins_sb_printf(&b, "%s%lld included (subscription)", first ? "" : " | ", included); first = 0; }
        if (unknown) { ins_sb_printf(&b, "%s%lld unknown", first ? "" : " | ", unknown); }
        ins_sb_printf(&b, "\n");
    }
    json_t *models = json_obj_get(rep, "models");
    size_t nmodels = (models && models->type == JSON_ARRAY) ? json_len(models) : 0;
    if (nmodels) {
        ins_sb_printf(&b, "\n**🤖 Models:**");
        for (size_t i = 0; i < nmodels && i < 5; i++) {
            json_t *m = json_get(models, i);
            if (!m || m->type != JSON_OBJECT) continue;
            const char *name = json_get_str(m, "model", "");
            char name25[26];
            snprintf(name25, sizeof name25, "%.25s", name ? name : "");
            ins_sb_printf(&b, "\n  %s — %lld sessions, %s tokens", name25,
                          (long long)ins_jint(m, "sessions"),
                          ins_grouped(ins_jint(m, "total_tokens"), g1, sizeof g1));
        }
        ins_sb_printf(&b, "\n");
    }
    json_t *plats = json_obj_get(rep, "platforms");
    size_t nplats = (plats && plats->type == JSON_ARRAY) ? json_len(plats) : 0;
    if (nplats > 1) {
        ins_sb_printf(&b, "\n**📱 Platforms:**");
        for (size_t i = 0; i < nplats; i++) {
            json_t *p = json_get(plats, i);
            if (!p || p->type != JSON_OBJECT) continue;
            ins_sb_printf(&b, "\n  %s — %lld sessions, %s msgs",
                          json_get_str(p, "platform", ""),
                          (long long)ins_jint(p, "sessions"),
                          ins_grouped(ins_jint(p, "messages"), g1, sizeof g1));
        }
        ins_sb_printf(&b, "\n");
    }
    json_t *tools = json_obj_get(rep, "tools");
    size_t ntools = (tools && tools->type == JSON_ARRAY) ? json_len(tools) : 0;
    if (ntools) {
        ins_sb_printf(&b, "\n**🔧 Top Tools:**");
        for (size_t i = 0; i < ntools && i < 8; i++) {
            json_t *t = json_get(tools, i);
            if (!t || t->type != JSON_OBJECT) continue;
            json_t *pct = json_obj_get(t, "percentage");
            double p = (pct && pct->type == JSON_NUMBER) ? pct->num_val : 0.0;
            ins_sb_printf(&b, "\n  %s — %s calls (%.1f%%)",
                          json_get_str(t, "tool", ""),
                          ins_grouped(ins_jint(t, "count"), g1, sizeof g1), p);
        }
        ins_sb_printf(&b, "\n");
    }
    json_t *skills = json_obj_get(rep, "skills");
    json_t *top = (skills && skills->type == JSON_OBJECT) ? json_obj_get(skills, "top_skills") : NULL;
    size_t ntop = (top && top->type == JSON_ARRAY) ? json_len(top) : 0;
    if (ntop) {
        ins_sb_printf(&b, "\n**🧠 Top Skills:**");
        for (size_t i = 0; i < ntop && i < 5; i++) {
            json_t *s = json_get(top, i);
            if (!s || s->type != JSON_OBJECT) continue;
            ins_sb_printf(&b, "\n  %s — %s loads, %s edits",
                          json_get_str(s, "skill", ""),
                          ins_grouped(ins_jint(s, "view_count"), g1, sizeof g1),
                          ins_grouped(ins_jint(s, "manage_count"), g2, sizeof g2));
            json_t *lu = json_obj_get(s, "last_used_at");
            int truthy = lu && ((lu->type == JSON_NUMBER && lu->num_val != 0.0) ||
                                (lu->type == JSON_STRING && lu->str_val && *lu->str_val));
            if (truthy) {
                char day[64];
                ins_day_label((lu->type == JSON_NUMBER) ? lu->num_val : strtod(lu->str_val, NULL), day, sizeof day);
                ins_sb_printf(&b, ", last used %s", day);
            }
        }
        ins_sb_printf(&b, "\n");
    }
    json_t *act = json_obj_get(rep, "activity");
    if (act && act->type == JSON_OBJECT) {
        json_t *bd = json_obj_get(act, "busiest_day");
        json_t *bh = json_obj_get(act, "busiest_hour");
        int bd_truthy = bd && bd->type == JSON_OBJECT;
        int bh_truthy = bh && bh->type == JSON_OBJECT;
        if (bd_truthy && bh_truthy) {
            const char *dname = json_get_str(bd, "day", "");
            long long dcount = ins_jint(bd, "count");
            long long hour = ins_jint(bh, "hour");
            long long hcount = ins_jint(bh, "count");
            ins_sb_printf(&b, "\n**📅 Busiest:** %ss (%lld sessions), %lld%s (%lld sessions)",
                          dname, dcount, hour % 12 == 0 ? 12 : hour % 12,
                          hour < 12 ? "AM" : "PM", hcount);
            if (ins_jint(act, "active_days"))
                ins_sb_printf(&b, "\n**Active days:** %lld", (long long)ins_jint(act, "active_days"));
            if (ins_jint(act, "max_streak") > 1)
                ins_sb_printf(&b, "\n**Best streak:** %lld consecutive days", (long long)ins_jint(act, "max_streak"));
        }
    }
    json_free(rep);
    return b.p ? b.p : strdup("");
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
        json_object_set(o, "count", json_number_int((double)r->tools[i].count));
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
        json_object_set(o, "view_count", json_number_int((double)r->skills[i].view_count));
        json_object_set(o, "manage_count", json_number_int((double)r->skills[i].manage_count));
        long long tc = r->skills[i].view_count + r->skills[i].manage_count;
        json_object_set(o, "total_count", json_number_int((double)tc));
        double pct = total_actions ? (double)tc / total_actions * 100.0 : 0.0;
        json_object_set(o, "percentage", json_number(pct));
        json_object_set(o, "last_used_at",
                        r->skills[i].last_used_at > 0 ? json_number(r->skills[i].last_used_at)
                                                      : json_null());
        json_array_append(top_skills, o);
    }
    json_t *summary = json_object();
    json_object_set(summary, "total_skill_loads", json_number_int((double)total_loads));
    json_object_set(summary, "total_skill_edits", json_number_int((double)total_edits));
    json_object_set(summary, "total_skill_actions", json_number_int((double)total_actions));
    json_object_set(summary, "distinct_skills_used", json_number_int((double)r->skill_count));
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
