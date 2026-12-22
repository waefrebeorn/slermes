/* active_sessions_holders.c -- summarize_holders + active_session_limit_message, JSON interface.
 *
 * The NUL-separated convention in active_sessions_ports.c cannot express what these two functions
 * actually read: entries are dicts with `surface` and `started_at`, and the age is `now - min(started)`
 * where now is the wall clock. Neither had a measured gate (both sat at STUB_GATE, the message at
 * DUPLICATE), and the message port printed the pre-refactor wording:
 *
 *   "Slermes is at the active session limit (a/m). Try again when another session finishes."
 *
 * while upstream now says
 *
 *   f"Slermes is at the active session limit ({active_count}/{max_sessions})."
 *   f"{' Held by: ' + held + '.' if held else ''} Try again when another session finishes."
 *
 * with held = summarize_holders(entries): surfaces counted, sorted by (-count, name), "s xN" when N>1,
 * plus ", oldest <age> ago" from the earliest started_at.
 *
 * `now` is a parameter rather than time(NULL) so a gate can hold it still; the twin patches
 * time.time to the same value. `_optional_float` semantics: non-numeric, None and 0 are not "started".
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "json.h"

/* format_age(seconds) -> "Xm" | "Xh" | "XhYm"  (slermes_cli/active_sessions.py:format_age) */
void as_holders_format_age(double seconds, char *out, size_t cap) {
    if (seconds < 0) seconds = 0;
    int minutes = (int)(seconds / 60.0);
    if (minutes < 60) { snprintf(out, cap, "%dm", minutes); return; }
    int hours = minutes / 60;
    minutes = minutes % 60;
    if (!minutes) snprintf(out, cap, "%dh", hours);
    else snprintf(out, cap, "%dh%dm", hours, minutes);
}

/* _optional_float(value): float(value) when it looks numeric, else None. 0.0 is falsy in the
 * comprehension `[t for t in (...) if t]`, so a zero start time contributes no age. */
static int optional_float(const json_t *v, double *out) {
    if (!v) return 0;
    if (v->type == JSON_NUMBER) { *out = v->num_val; return *out != 0.0; }
    if (v->type == JSON_STRING) {
        const char *s = v->str_val;
        while (*s && isspace((unsigned char)*s)) s++;
        if (!*s) return 0;
        char *end = NULL;
        double d = strtod(s, &end);
        if (end == s) return 0;
        while (*end && isspace((unsigned char)*end)) end++;
        if (*end) return 0;
        *out = d;
        return d != 0.0;
    }
    return 0;
}

typedef struct { char surface[128]; int count; } holder_t;

/* summarize_holders(entries) with `now` supplied. Returns a malloc'd string (never NULL). */
char *activesess_summarize_holders_json(const char *entries_json, double now) {
    char *out = NULL;
    char *perr = NULL;
    json_t *arr = entries_json ? json_parse(entries_json, &perr) : NULL;
    free(perr);
    if (!arr || arr->type != JSON_ARRAY || arr->c.count == 0) {
        if (arr) json_free(arr);
        return strdup("");
    }

    holder_t *h = (holder_t *)calloc(arr->c.count, sizeof(holder_t));
    size_t nh = 0;
    double oldest = 0.0;
    int have_oldest = 0;

    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *e = arr->c.items[i];
        const char *surface = "unknown";
        if (e && e->type == JSON_OBJECT) {
            json_t *s = json_obj_get(e, "surface");
            /* str(e.get("surface") or "unknown"): falsy (None, "", 0) all become "unknown" */
            if (s && s->type == JSON_STRING && s->str_val[0]) surface = s->str_val;
            else if (s && s->type == JSON_NUMBER && s->num_val != 0.0) {
                static char numbuf[64];
                snprintf(numbuf, sizeof numbuf, "%g", s->num_val);
                surface = numbuf;
            } else if (s && s->type == JSON_BOOL && s->bool_val) surface = "True";
            json_t *st = json_obj_get(e, "started_at");
            double t = 0.0;
            if (optional_float(st, &t)) {
                if (!have_oldest || t < oldest) { oldest = t; have_oldest = 1; }
            }
        }
        size_t k = 0;
        for (; k < nh; k++) if (strcmp(h[k].surface, surface) == 0) { h[k].count++; break; }
        if (k == nh) {
            snprintf(h[nh].surface, sizeof h[nh].surface, "%s", surface);
            h[nh].count = 1;
            nh++;
        }
    }

    /* sorted(counts.items(), key=lambda kv: (-kv[1], kv[0])) */
    for (size_t i = 1; i < nh; i++) {
        holder_t key = h[i];
        size_t j = i;
        while (j > 0 && (h[j - 1].count < key.count ||
                         (h[j - 1].count == key.count && strcmp(h[j - 1].surface, key.surface) > 0))) {
            h[j] = h[j - 1];
            j--;
        }
        h[j] = key;
    }

    char *buf = NULL;
    size_t len = 0;
    FILE *mem = open_memstream(&buf, &len);
    if (!mem) { free(h); json_free(arr); return strdup(""); }
    for (size_t i = 0; i < nh; i++) {
        if (i) fputs(", ", mem);
        if (h[i].count > 1) fprintf(mem, "%s x%d", h[i].surface, h[i].count);
        else fputs(h[i].surface, mem);
    }
    if (have_oldest) {
        char age[64];
        as_holders_format_age(now - oldest, age, sizeof age);
        fprintf(mem, ", oldest %s ago", age);
    }
    fclose(mem);
    free(h);
    json_free(arr);
    return buf ? buf : strdup("");
}

/* active_session_limit_message(active_count, max_sessions, entries=None, now=...) */
char *activesess_limit_message(int active_count, int max_sessions, const char *entries_json, double now) {
    char *held = activesess_summarize_holders_json(entries_json, now);
    char *out = NULL;
    if (held && held[0])
        asprintf(&out, "Slermes is at the active session limit (%d/%d). Held by: %s. "
                       "Try again when another session finishes.", active_count, max_sessions, held);
    else
        asprintf(&out, "Slermes is at the active session limit (%d/%d). "
                       "Try again when another session finishes.", active_count, max_sessions);
    free(held);
    return out;
}
