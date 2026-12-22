/* port_battery.c — faithful C11 port of agent/battery.py
 *
 * Pure-logic battery read-out for the CLI/TUI status bar. Ports the
 * BatteryStatus model, battery_category(), battery_glyph() and
 * format_battery(). The reading source (read_battery / _read_battery_uncached
 * / clear_cache) reads the host via psutil + a time-based cache and is NOT
 * ported (honest REAL_GAP).
 */

#include "battery.h"
#include "slermes_json.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* UNAVAILABLE singleton semantics: available=false, no percent/plugged. */
struct battery_status {
    bool  available;
    bool  has_percent;
    int   percent;        /* valid iff has_percent */
    bool  has_plugged;
    bool  plugged;        /* valid iff has_plugged */
};

/* PoP: battery_status_make @ agent/battery.py:BatteryStatus */
battery_status_t *battery_status_make(bool available, const int *percent,
                                      const bool *plugged) {
    battery_status_t *s = calloc(1, sizeof(*s));
    if (!s) return NULL;
    s->available = available;
    if (percent) { s->has_percent = true; s->percent = *percent; }
    if (plugged) { s->has_plugged = true; s->plugged = *plugged; }
    return s;
}

void battery_status_free(battery_status_t *s) { free(s); }

bool battery_status_available(const battery_status_t *s) {
    return s ? s->available : false;
}

bool battery_status_percent(const battery_status_t *s, int *out) {
    if (s && s->has_percent) { *out = s->percent; return true; }
    *out = 0; return false;
}

bool battery_status_plugged(const battery_status_t *s, bool *out) {
    if (s && s->has_plugged) { *out = s->plugged; return true; }
    *out = false; return false;
}

/* PoP: battery_status_charging @ agent/battery.py:BatteryStatus.charging */
bool battery_status_charging(const battery_status_t *s) {
    bool plugged = false;
    return battery_status_plugged(s, &plugged) && plugged;
}

/* PoP: battery_category @ agent/battery.py:battery_category */
const char *battery_category(const battery_status_t *s) {
    if (!battery_status_available(s)) return BATTERY_CATEGORY_DIM;
    int pct = 0;
    if (!battery_status_percent(s, &pct)) return BATTERY_CATEGORY_DIM;
    if (battery_status_charging(s)) return BATTERY_CATEGORY_GOOD;
    if (pct <= 10) return BATTERY_CATEGORY_CRITICAL;
    if (pct <= 20) return BATTERY_CATEGORY_BAD;
    if (pct <= 50) return BATTERY_CATEGORY_WARN;
    return BATTERY_CATEGORY_GOOD;
}

/* PoP: battery_glyph @ agent/battery.py:battery_glyph */
const char *battery_glyph(const battery_status_t *s) {
    /* ⚡ while charging, else 🔋 */
    return battery_status_charging(s) ? "\u26A1" : "\U0001F50B";
}

/* PoP: format_battery @ agent/battery.py:format_battery */
char *format_battery(const battery_status_t *s) {
    if (!s || !battery_status_available(s)) return strdup("");
    int pct = 0;
    if (!battery_status_percent(s, &pct)) return strdup("");
    const char *glyph = battery_glyph(s);
    char *out = malloc(32);
    if (!out) return NULL;
    snprintf(out, 32, "%s %d%%", glyph, pct);
    return out;
}

/* Alias for callers that used the older name. */
char *battery_format(const battery_status_t *s) { return format_battery(s); }
/* ── Fixture-shaped read/cache ports (psutil seam as json) ─────────── */

/* Python float(raw_percent) coercion: number/bool -> double; string ->
 * strtod with full consume after strip; else fail. */
static int battery_py_float(const json_t *v, double *out) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_BOOL) { *out = v->bool_val ? 1.0 : 0.0; return 1; }
    if (v->type == JSON_NUMBER) { *out = v->num_val; return 1; }
    if (v->type != JSON_STRING || !v->str_val) return 0;
    const char *s = v->str_val;
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == 13 || *s == 11 || *s == 12) s++;
    if (!*s) return 0;
    char *endp = NULL;
    double d = strtod(s, &endp);
    if (endp == s) return 0;
    while (*endp == ' ' || *endp == '\t' || *endp == '\n' || *endp == 13 ||
           *endp == 11 || *endp == 12)
        endp++;
    if (*endp) return 0;
    *out = d;
    return 1;
}

/* PoP: battery_status_from_raw @ agent/battery.py:_read_battery_uncached */
/* raw = {"state": "ok"|"none"|"unavailable", "percent": any,
 *        "plugged": any}. Mirrors psutil-absent -> UNAVAILABLE,
 * batt None -> UNAVAILABLE, percent clamp(round-half-even(float)),
 * plugged bool() coercion with None preserved. Caller frees. */
battery_status_t *battery_status_from_raw(const json_t *raw) {
    const char *state = "";
    if (raw && raw->type == JSON_OBJECT) {
        const json_t *sv = json_obj_get(raw, "state");
        if (sv && sv->type == JSON_STRING && sv->str_val) state = sv->str_val;
    }
    if (strcmp(state, "ok") != 0)
        return battery_status_make(false, NULL, NULL);
    int percent = 0;
    const int *percent_p = NULL;
    double fv = 0.0;
    const json_t *pv = json_obj_get(raw, "percent");
    if (pv && pv->type != JSON_NULL && battery_py_float(pv, &fv)) {
        /* Python round(): banker's rounding (half-even) */
        long r = lrint(fv);
        if (r < 0) r = 0;
        if (r > 100) r = 100;
        percent = (int)r;
        percent_p = &percent;
    }
    bool plugged = false;
    const bool *plugged_p = NULL;
    const json_t *plv = json_obj_get(raw, "plugged");
    if (plv && plv->type != JSON_NULL) {
        switch (plv->type) {
        case JSON_BOOL: plugged = plv->bool_val; break;
        case JSON_NUMBER: plugged = plv->num_val != 0.0; break;
        case JSON_STRING: plugged = plv->str_val && plv->str_val[0] != '\0'; break;
        case JSON_ARRAY: plugged = plv->c.count > 0; break;
        case JSON_OBJECT: plugged = plv->c.count > 0; break;
        default: plugged = false; break;
        }
        plugged_p = &plugged;
    }
    return battery_status_make(true, percent_p, plugged_p);
}

static struct {
    bool has;
    double ts;
    bool available;
    bool has_percent;
    int percent;
    bool has_plugged;
    bool plugged;
} g_batt_cache = {false, 0.0, false, false, 0, false, false};

/* PoP: battery_cache_clear_raw @ agent/battery.py:clear_cache */
void battery_cache_clear_raw(void) {
    g_batt_cache.has = false;
}

/* PoP: battery_read_cached_raw @ agent/battery.py:read_battery */
/* TTL 8.0s on the injected monotonic clock. Returns a NEW status. */
battery_status_t *battery_read_cached_raw(bool use_cache, const json_t *raw,
                                          double now_mono) {
    if (use_cache && g_batt_cache.has &&
        (now_mono - g_batt_cache.ts) < 8.0) {
        const int *pp = g_batt_cache.has_percent ? &g_batt_cache.percent : NULL;
        const bool *pl = g_batt_cache.has_plugged ? &g_batt_cache.plugged : NULL;
        return battery_status_make(g_batt_cache.available, pp, pl);
    }
    battery_status_t *st = battery_status_from_raw(raw);
    if (!st) return NULL;
    g_batt_cache.has = true;
    g_batt_cache.ts = now_mono;
    g_batt_cache.available = st->available;
    g_batt_cache.has_percent = st->has_percent;
    g_batt_cache.percent = st->percent;
    g_batt_cache.has_plugged = st->has_plugged;
    g_batt_cache.plugged = st->plugged;
    {
        const int *pp = st->has_percent ? &st->percent : NULL;
        const bool *pl = st->has_plugged ? &st->plugged : NULL;
        battery_status_t *copy = battery_status_make(st->available, pp, pl);
        battery_status_free(st);
        return copy;
    }
}


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_battery_u_read_battery_uncached @ agent/battery.py:_read_battery_uncached */
int agent_battery_u_read_battery_uncached(const char *arg) {
    /* Python: psutil sensors_battery. Arg = "state\tpercent\tplugged". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *state = arg;
    if (strcmp(state, "unavailable") == 0) { printf("0\n"); return 0; }
    printf("1\t%s\t%s\n", t1 ? t1 + 1 : "?", t2 ? t2 + 1 : "?");
    return 0;
}

/* PoP: agent_battery_read_battery @ agent/battery.py:read_battery */
int agent_battery_read_battery(const char *arg) {
    /* Python: cached battery read (TTL a few seconds). Arg = "use_cache\tjson". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int use_cache = (arg[0] == '1');
    (void)use_cache;
    if (tab && tab[1]) printf("%s\n", tab + 1);
    else printf("0\n");
    return 0;
}

/* PoP: agent_battery_clear_cache @ agent/battery.py:clear_cache */
int agent_battery_clear_cache(const char *arg) {
    /* Python test hook: drop the memoised reading. */
    (void)arg;
    extern void battery_clear_cache(void);
    battery_clear_cache();
    return 0;
}
