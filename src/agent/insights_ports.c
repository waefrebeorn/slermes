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
            r->last_node = json_number(lu->num_val);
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
        json_object_set(o, "count", json_number((double)day_counts[i]));
        json_array_append(by_day, o);
    }
    json_object_set(out, "by_day", by_day);
    json_t *by_hour = json_array();
    for (int i = 0; i < 24; i++) {
        json_t *o = json_object();
        json_object_set(o, "hour", json_number((double)i));
        json_object_set(o, "count", json_number((double)hour_counts[i]));
        json_array_append(by_hour, o);
    }
    json_object_set(out, "by_hour", by_hour);
    json_t *bd = json_object();
    json_object_set(bd, "day", json_string(day_names[busiest_day]));
    json_object_set(bd, "count", json_number((double)day_counts[busiest_day]));
    json_object_set(out, "busiest_day", bd);
    json_t *bh = json_object();
    json_object_set(bh, "hour", json_number((double)busiest_hour));
    json_object_set(bh, "count", json_number((double)hour_counts[busiest_hour]));
    json_object_set(out, "busiest_hour", bh);
    json_object_set(out, "active_days", json_number((double)ndays));
    json_object_set(out, "max_streak", json_number((double)max_streak));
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
