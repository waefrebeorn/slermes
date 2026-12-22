/* port_billing_usage.c — faithful C11 port of agent/billing_usage.py
 *
 * Pure-logic dollar usage model for the billing/subscription surfaces.
 * Reuses: account_usage_fmt_usd() (include/slermes_account_usage.h),
 *          libjson (json_t, json_get_*, json_dumps).
 * No IO/network: build_usage_model() and _dev_fixture_usage_model() are NOT
 * ported (they fetch account-info over the network) — they remain honest
 * REAL_GAPs. usage_model_from_account() consumes an already-parsed JSON
 * object, mirroring the real data flow.
 */

#define _XOPEN_SOURCE 700   /* strptime() (glibc X/Open extension) */

#include "billing_usage.h"
#include "slermes_account_usage.h"   /* account_usage_fmt_usd (reuse _fmt_usd) */
#include "slermes_json.h"             /* libjson */
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <ctype.h>

#define LOW_BALANCE_THRESHOLD_USD 5.0

/* PoP: billing_usage_finite @ agent/billing_usage.py:_finite */
bool billing_usage_finite(const void *json_value, double *out) {
    const json_t *v = (const json_t *)json_value;
    if (!v || v->type != JSON_NUMBER) { *out = 0.0; return false; }
    double f = v->num_val;
    if (!isfinite(f)) { *out = 0.0; return false; }
    *out = f;
    return true;
}

/* PoP: billing_usage_fmt_usd @ agent/billing_usage.py:_fmt_usd */
/* PoP: billing_usage_fmt_usd @ agent/billing_usage.py:_fmt_usd */
void billing_usage_fmt_usd(double value, char *buf, size_t sz) {
    account_usage_fmt_usd(value, buf, sz);
}

/* Calendar validity of a parsed tm. datetime.strptime() REJECTS an out-of-range day ("2026-02-30"),
 * but strptime(3) only bounds tm_mday to 1-31 and happily returns Feb 30 -- which the port then
 * rendered as "Feb 30, 2026" while Python returned the raw text. */
static bool usage_renews_calendar_ok(const struct tm *t) {
    static const int mdays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int y = t->tm_year + 1900, mon = t->tm_mon + 1, day = t->tm_mday;
    if (mon < 1 || mon > 12) return false;
    int dim = mdays[mon - 1];
    if (mon == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) dim = 29;
    return day >= 1 && day <= dim;
}

static char *usage_renews_label(const struct tm *t) {
    char mon[16];
    strftime(mon, sizeof(mon), "%b", t);
    int day = t->tm_mday;
    size_t need = strlen(mon) + 32;
    char *out = malloc(need);
    if (out) snprintf(out, need, "%s %d, %d", mon, day, t->tm_year + 1900);
    return out;
}

/* PoP: billing_usage_format_renews @ agent/billing_usage.py:format_renews */
char *billing_usage_format_renews(const char *value) {
    if (!value) return NULL;
    char *text = strdup(value);
    if (!text) return NULL;
    /* strip surrounding whitespace */
    char *s = text;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t L = strlen(s);
    while (L > 0 && isspace((unsigned char)s[L-1])) s[--L] = '\0';
    if (*s == '\0') { free(text); return NULL; }

    /* ISO normalize: 'Z' suffix -> '+00:00' so fromisoformat-like parse works. */
    char iso[64];
    snprintf(iso, sizeof(iso), "%s", s);
    size_t il = strlen(iso);
    if (il > 0 && iso[il-1] == 'Z') {
        iso[il-1] = '+';
        if (il + 5 < sizeof(iso)) {
            iso[il] = '0'; iso[il+1] = '0'; iso[il+2] = ':';
            iso[il+3] = '0'; iso[il+4] = '0'; iso[il+5] = '\0';
        }
    }

    struct tm tm;
    char *out = NULL;
    bool done = false;

    /* Basic ISO date form YYYYMMDD. datetime.fromisoformat() accepts it (Python >= 3.11), so
     * "20260724" must render "Jul 24, 2026"; strptime(3) has no such format, so the old code
     * fell through to the raw text and reported "20260724". */
    if (L == 8) {
        bool digits = true;
        for (int i = 0; i < 8; i++) if (!isdigit((unsigned char)s[i])) { digits = false; break; }
        if (digits) {
            memset(&tm, 0, sizeof(tm));
            tm.tm_year = (s[0]-'0')*1000 + (s[1]-'0')*100 + (s[2]-'0')*10 + (s[3]-'0') - 1900;
            tm.tm_mon  = (s[4]-'0')*10 + (s[5]-'0') - 1;
            tm.tm_mday = (s[6]-'0')*10 + (s[7]-'0');
            if (usage_renews_calendar_ok(&tm)) { out = usage_renews_label(&tm); done = true; }
        }
    }

    /* Try full ISO parse. */
    if (!done) {
        memset(&tm, 0, sizeof(tm));
        if ((strptime(iso, "%Y-%m-%dT%H:%M:%S%z", &tm) ||
             strptime(iso, "%Y-%m-%dT%H:%M:%S", &tm) ||
             strptime(iso, "%Y-%m-%d %H:%M:%S", &tm)) && usage_renews_calendar_ok(&tm)) {
            out = usage_renews_label(&tm);
            done = true;
        }
    }
    if (!done) {
        memset(&tm, 0, sizeof(tm));
        if (L >= 10 && strptime(s, "%Y-%m-%d", &tm) && usage_renews_calendar_ok(&tm)) {
            out = usage_renews_label(&tm);
            done = true;
        }
    }
    if (!done) {
        /* Unparsable -> return the raw text unchanged. */
        out = strdup(s);
    }
    free(text);
    return out ? out : strdup("");
}

/* ===================== UsageBar ===================== */
struct usage_bar {
    char  *kind;
    double remaining_usd;
    double total_usd;
    double spent_usd;
};

/* PoP: usage_bar_make @ agent/billing_usage.py:UsageBar */
usage_bar_t *usage_bar_make(const char *kind, double remaining, double total,
                            double spent) {
    usage_bar_t *b = calloc(1, sizeof(*b));
    if (!b) return NULL;
    b->kind = strdup(kind ? kind : "");
    b->remaining_usd = remaining;
    b->total_usd = total;
    b->spent_usd = spent;
    return b;
}

void usage_bar_free(usage_bar_t *b) {
    if (!b) return;
    free(b->kind);
    free(b);
}

const char *usage_bar_kind(const usage_bar_t *b)    { return b ? b->kind : ""; }
double      usage_bar_remaining(const usage_bar_t *b){ return b ? b->remaining_usd : 0.0; }
double      usage_bar_total(const usage_bar_t *b)   { return b ? b->total_usd : 0.0; }
double      usage_bar_spent(const usage_bar_t *b)   { return b ? b->spent_usd : 0.0; }

/* PoP: usage_bar_pct_used @ agent/billing_usage.py:UsageBar.pct_used */
bool usage_bar_pct_used(const usage_bar_t *b, int *out_pct) {
    if (!b || strcmp(b->kind, "plan") != 0 || b->total_usd <= 0) return false;
    /* Python's round() is ROUND-HALF-TO-EVEN on the exact double (round(12.5) == 12).
     * C round() rounds half AWAY FROM ZERO, so a plan 2.5/20 spent read 13% here and 12% in
     * Python -- measured by oracle_billing_usage case model_plan_half_even_rounding.
     * rint() honours the default FE_TONEAREST mode and reproduces the banker's rounding. */
    int pct = (int)rint(b->spent_usd / b->total_usd * 100.0);
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    *out_pct = pct;
    return true;
}

/* PoP: usage_bar_fill_fraction @ agent/billing_usage.py:UsageBar.fill_fraction */
double usage_bar_fill_fraction(const usage_bar_t *b) {
    if (!b || b->total_usd <= 0) return 0.0;
    double f = b->remaining_usd / b->total_usd;
    if (f < 0.0) f = 0.0;
    if (f > 1.0) f = 1.0;
    return f;
}

/* ===================== UsageModel ===================== */
struct usage_model {
    bool   available;
    char  *status;
    char  *plan_name;
    char  *renews_at;
    char  *renews_display;
    double subscription_remaining_usd;
    double topup_remaining_usd;
    double total_spendable_usd;
    bool subscription_remaining_present;
    bool topup_remaining_present;
    bool total_spendable_present;
    usage_bar_t *plan_bar;
    usage_bar_t *topup_bar;
};

static usage_model_t *usage_model_make_available_false(void) {
    usage_model_t *m = calloc(1, sizeof(*m));
    if (!m) return NULL;
    m->available = false;
    m->status = strdup("free");
    /* All numeric fields are absent (Python's dataclass defaults -> None). */
    m->subscription_remaining_present = false;
    m->topup_remaining_present = false;
    m->total_spendable_present = false;
    return m;
}

/* PoP: usage_window_active @ agent/credits_tracker.py:_window_seed_fields */
/* True when account.usage_window carries a READABLE gauges list containing an all-scope gauge.
 * _window_seed_fields() returns None for an absent, empty or partial window, and the caller then
 * reports available=False: a usage-window plan has no monthly credit grant, so the dollar bars do
 * not apply (usage_model_from_account returns the unavailable model instead). The port ignored
 * usage_window entirely, so a complete window account came back available=True with healthy bars. */
static bool usage_window_active(const json_t *uw) {
    const json_t *gauges = NULL;
    json_t *parsed = NULL;
    if (!uw) return false;
    if (uw->type == JSON_OBJECT) gauges = json_obj_get(uw, "gauges");
    else if (uw->type == JSON_STRING && uw->str_val) {
        /* The wire form may be the JSON text of the list (header-supplied). */
        parsed = json_parse(uw->str_val, NULL);
        gauges = parsed;
    }
    bool active = false;
    if (gauges && gauges->type == JSON_ARRAY) {
        const char *seen[16];
        int nseen = 0;
        for (size_t i = 0; i < gauges->c.count && !active; i++) {
            const json_t *g = gauges->c.items[i];
            if (!g || g->type != JSON_OBJECT) continue;
            const char *gid = json_get_str(g, "id", NULL);
            const char *scope = json_get_str(g, "scope", NULL);
            const json_t *bp = json_obj_get(g, "used_bp");
            if (!gid || !*gid || !scope) continue;
            if (strcmp(scope, "all") != 0 && strcmp(scope, "top_tier") != 0) continue;
            if (!bp || bp->type != JSON_NUMBER) continue;
            double v = bp->num_val;
            /* isinstance(used_bp, int) and 0 <= used_bp <= BP_FULL(10000) */
            if (v != (double)(long long)v || v < 0.0 || v > 10000.0) continue;
            bool dup = false;
            for (int k = 0; k < nseen; k++)
                if (strcmp(seen[k], gid) == 0) { dup = true; break; }
            if (dup) continue;
            if (nseen < 16) seen[nseen++] = gid;
            if (strcmp(scope, "all") == 0) active = true;
        }
    }
    if (parsed) json_free(parsed);
    return active;
}

/* Python `getattr(account_info, "logged_in", False)` in an `if not ...` test: PYTHON TRUTHINESS.
 * json_get_bool() coerces the strings "true"/"false" to booleans, so logged_in="false" (a truthy
 * string in Python) read as logged-out here and the model came back unavailable. */
static bool usage_json_truthy(const json_t *v) {
    if (!v) return false;
    switch (v->type) {
        case JSON_NULL:   return false;
        case JSON_BOOL:   return v->bool_val;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_len > 0;
        default:          return true;   /* arrays/objects: non-empty in practice */
    }
}

/* PoP: usage_model_from_account @ agent/billing_usage.py:usage_model_from_account */
usage_model_t *usage_model_from_account(const void *account_info_json) {
    const json_t *ai = (const json_t *)account_info_json;
    if (!ai || ai->type != JSON_OBJECT) return usage_model_make_available_false();

    if (!usage_json_truthy(json_obj_get(ai, "logged_in")))
        return usage_model_make_available_false();
    /* A complete usage window replaces the credit bars (see usage_window_active). */
    if (usage_window_active(json_obj_get(ai, "usage_window")))
        return usage_model_make_available_false();

    /* paid_service_access_info */
    json_t *access = json_obj_get(ai, "paid_service_access_info");
    /* subscription */
    json_t *sub = json_obj_get(ai, "subscription");
    /* paid_service_access: Python uses `paid is False` (identity, not
     * truthiness) -> only a literal JSON false triggers "depleted";
     * null/absent (None) does NOT. */
    json_t *paid_node = json_obj_get(ai, "paid_service_access");
    bool paid_is_false = (paid_node && paid_node->type == JSON_BOOL && paid_node->bool_val == false);

    double sub_remaining = 0, topup_remaining = 0, total_usable = 0;
    bool has_sub_rem = billing_usage_finite(json_obj_get(access, "subscription_credits_remaining"), &sub_remaining);
    bool has_topup    = billing_usage_finite(json_obj_get(access, "purchased_credits_remaining"), &topup_remaining);
    bool has_total    = billing_usage_finite(json_obj_get(access, "total_usable_credits"), &total_usable);

    /* None-valued strings are stored as NULL to mirror Python's None -> JSON null. */
    const char *plan_name = json_get_str(sub, "plan", NULL);
    const char *renews_at = json_get_str(sub, "current_period_end", NULL);
    double monthly = 0;
    bool has_monthly = billing_usage_finite(json_obj_get(sub, "monthly_credits"), &monthly);

    bool has_subscription = (plan_name && *plan_name) || (has_monthly && monthly > 0);

    /* total spendable: prefer server total; else sum the parts. */
    double total_spendable;
    bool has_total_spendable;
    if (has_total) { total_spendable = total_usable; has_total_spendable = true; }
    else {
        double parts[2];
        int n = 0;
        if (has_sub_rem) parts[n++] = sub_remaining;
        if (has_topup)   parts[n++] = topup_remaining;
        if (n > 0) { total_spendable = 0; for (int i=0;i<n;i++) total_spendable += parts[i]; has_total_spendable = true; }
        else { has_total_spendable = false; }
    }

    /* status classification */
    const char *status;
    if (paid_is_false) status = "depleted";
    else if (!has_subscription && !(has_topup && topup_remaining > 0)) status = "free";
    else if (has_total_spendable && total_spendable < LOW_BALANCE_THRESHOLD_USD) status = "low";
    else status = "healthy";

    /* plan bar */
    usage_bar_t *plan_bar = NULL;
    if (has_monthly && monthly > 0 && has_sub_rem) {
        double remaining = sub_remaining;
        if (remaining < 0) remaining = 0;
        if (remaining > monthly) remaining = monthly;
        double spent = monthly - sub_remaining;
        if (spent < 0) spent = 0;
        plan_bar = usage_bar_make("plan", remaining, monthly, spent);
    }

    /* topup bar */
    usage_bar_t *topup_bar = NULL;
    if (has_topup && topup_remaining > 0) {
        topup_bar = usage_bar_make("topup", topup_remaining, topup_remaining, 0.0);
    }

    char *renews_display = billing_usage_format_renews(renews_at);

    usage_model_t *m = calloc(1, sizeof(*m));
    if (!m) { usage_bar_free(plan_bar); usage_bar_free(topup_bar); free(renews_display); return NULL; }
    m->available = true;
    m->status = strdup(status);
    m->plan_name = plan_name ? strdup(plan_name) : NULL;   /* NULL -> JSON null (Python None) */
    m->renews_at = renews_at ? strdup(renews_at) : NULL;
    m->renews_display = renews_display;   /* already NULL when no renews_at */
    m->subscription_remaining_usd = has_sub_rem ? sub_remaining : 0.0;
    m->subscription_remaining_present = has_sub_rem;
    m->topup_remaining_usd = has_topup ? topup_remaining : 0.0;
    m->topup_remaining_present = has_topup;
    m->total_spendable_usd = has_total_spendable ? total_spendable : 0.0;
    m->total_spendable_present = has_total_spendable;
    m->plan_bar = plan_bar;
    m->topup_bar = topup_bar;
    return m;
}

void usage_model_free(usage_model_t *m) {
    if (!m) return;
    free(m->status);
    free(m->plan_name);
    free(m->renews_at);
    free(m->renews_display);
    usage_bar_free(m->plan_bar);
    usage_bar_free(m->topup_bar);
    free(m);
}

bool   usage_model_available(const usage_model_t *m)  { return m ? m->available : false; }
const char *usage_model_status(const usage_model_t *m){ return m ? m->status : "free"; }
const char *usage_model_plan_name(const usage_model_t *m){ return m ? m->plan_name : ""; }
const char *usage_model_renews_at(const usage_model_t *m){ return m ? m->renews_at : ""; }
const char *usage_model_renews_display(const usage_model_t *m){ return m ? m->renews_display : ""; }
double usage_model_subscription_remaining(const usage_model_t *m){ return m ? m->subscription_remaining_usd : 0.0; }
double usage_model_topup_remaining(const usage_model_t *m){ return m ? m->topup_remaining_usd : 0.0; }
double usage_model_total_spendable(const usage_model_t *m){ return m ? m->total_spendable_usd : 0.0; }

/* PoP: usage_model_has_topup @ agent/billing_usage.py:UsageModel.has_topup */
bool usage_model_has_topup(const usage_model_t *m) {
    return m && m->topup_remaining_usd > 0;
}

bool usage_model_has_subscription_remaining(const usage_model_t *m) {
    return m && m->subscription_remaining_present;
}
bool usage_model_has_topup_remaining(const usage_model_t *m) {
    return m && m->topup_remaining_present;
}
bool usage_model_has_total_spendable(const usage_model_t *m) {
    return m && m->total_spendable_present;
}

const usage_bar_t *usage_model_plan_bar(const usage_model_t *m)  { return m ? m->plan_bar : NULL; }
const usage_bar_t *usage_model_topup_bar(const usage_model_t *m) { return m ? m->topup_bar : NULL; }


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_billing_usage_build_usage_model @ agent/billing_usage.py:build_usage_model */
int agent_billing_usage_build_usage_model(const char *arg) {
    /* Python: fail-open usage model. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{\"available\": false}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{\"available\": false}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{\"available\": false}");
    return 0;
}

/* PoP: agent_billing_usage_u_dev_fixture_usage_model @ agent/billing_usage.py:_dev_fixture_usage_model */
int agent_billing_usage_u_dev_fixture_usage_model(const char *arg) {
    /* Python: fixture map. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("fixture usage model: %s\n", tab ? tab + 1 : "free");
    return 0;
}

static void ar49_fmt_float(double v, char *out, size_t outsz) {
    if (v == (double)(long long)v && v < 1e15 && v > -1e15) {
        snprintf(out, outsz, "%lld.0", (long long)v);
        return;
    }
    char tmp[64];
    snprintf(tmp, sizeof(tmp), "%.17g", v);
    for (int prec = 1; prec <= 17; prec++) {
        char cand[64];
        snprintf(cand, sizeof(cand), "%.*g", prec, v);
        if (strtod(cand, NULL) == v) {
            snprintf(out, outsz, "%s", cand);
            /* python repr keeps .0 for integral floats */
            if (!strchr(cand, '.') && !strchr(cand, 'e') && !strchr(cand, 'n')) {
                size_t l = strlen(out);
                if (l + 3 < outsz) { out[l] = '.'; out[l + 1] = '0'; out[l + 2] = '\0'; }
            }
            return;
        }
    }
    snprintf(out, outsz, "%s", tmp);
}

/* ── Fixture-shaped billing-usage port (batch 49) ──────────────────── */

static bool bu49_finite(const json_t *v, double *out) {
    if (!v || v->type != JSON_NUMBER) return false;
    double d = v->num_val;
    if (d != d || d == 1.0 / 0.0 || d == -1.0 / 0.0) return false;
    *out = d;
    return true;
}

/* PoP: bu49_usage_model_from_account_json @ agent/billing_usage.py:usage_model_from_account */
/* fx = {"logged_in": bool, "paid": bool|null, "access": {...}|null,
 *       "subscription": {"plan": str|null, "current_period_end": str|null,
 *                        "monthly_credits": number|null}|null,
 *       "threshold": float, "renews_display": str} — _finite/format_renews seams.
 * Render: available|status|plan|renews|renews_display|sub|topup|total|plan_bar|topup_bar */
char *bu49_usage_model_from_account_json(const json_t *fx) {
    bool logged_in = false;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(fx, "logged_in");
        if (v && v->type == JSON_BOOL) logged_in = v->bool_val;
    }
    if (!logged_in) return strdup("false");
    const json_t *access = json_obj_get(fx, "access");
    const json_t *sub = json_obj_get(fx, "subscription");
    double sub_rem = 0, topup_rem = 0, total_usable = 0, monthly = 0;
    bool have_sub_rem = false, have_topup = false, have_total = false, have_monthly = false;
    if (access && access->type == JSON_OBJECT) {
        have_sub_rem = bu49_finite(json_obj_get(access, "subscription_credits_remaining"), &sub_rem);
        have_topup = bu49_finite(json_obj_get(access, "purchased_credits_remaining"), &topup_rem);
        have_total = bu49_finite(json_obj_get(access, "total_usable_credits"), &total_usable);
    }
    const char *plan_name = NULL, *renews_at = NULL;
    if (sub && sub->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(sub, "plan");
        if (v && v->type == JSON_STRING && v->str_val) plan_name = v->str_val;
        v = json_obj_get(sub, "current_period_end");
        if (v && v->type == JSON_STRING && v->str_val) renews_at = v->str_val;
        have_monthly = bu49_finite(json_obj_get(sub, "monthly_credits"), &monthly);
    }
    bool has_subscription = (plan_name && plan_name[0]) || (have_monthly && monthly > 0);
    bool has_topup = have_topup && topup_rem > 0;
    bool have_total_spend = false;
    double total_spendable = 0;
    if (have_total) {
        total_spendable = total_usable;
        have_total_spend = true;
    } else if (have_sub_rem || have_topup) {
        total_spendable = (have_sub_rem ? sub_rem : 0) + (have_topup ? topup_rem : 0);
        have_total_spend = true;
    }
    const json_t *paid_v = json_obj_get(fx, "paid");
    bool paid_is_false = paid_v && paid_v->type == JSON_BOOL && !paid_v->bool_val;
    double threshold = 0;
    const json_t *thv = json_obj_get(fx, "threshold");
    if (thv && thv->type == JSON_NUMBER) threshold = thv->num_val;
    const char *status;
    if (paid_is_false) status = "depleted";
    else if (!has_subscription && !has_topup) status = "free";
    else if (have_total_spend && total_spendable < threshold) status = "low";
    else status = "healthy";
    const char *renews_display = "";
    {
        const json_t *v = json_obj_get(fx, "renews_display");
        if (v && v->type == JSON_STRING && v->str_val) renews_display = v->str_val;
    }
    char sub_s[64], top_s[64], tot_s[64];
    if (have_sub_rem) ar49_fmt_float(sub_rem, sub_s, sizeof(sub_s)); else snprintf(sub_s, sizeof(sub_s), "None");
    if (have_topup) ar49_fmt_float(topup_rem, top_s, sizeof(top_s)); else snprintf(top_s, sizeof(top_s), "None");
    if (have_total_spend) ar49_fmt_float(total_spendable, tot_s, sizeof(tot_s)); else snprintf(tot_s, sizeof(tot_s), "None");
    char plan_bar[256], topup_bar[256];
    snprintf(plan_bar, sizeof(plan_bar), "None");
    snprintf(topup_bar, sizeof(topup_bar), "None");
    if (have_monthly && monthly > 0 && have_sub_rem) {
        double rem = sub_rem < 0 ? 0 : (sub_rem > monthly ? monthly : sub_rem);
        double spent = monthly - sub_rem;
        if (spent < 0) spent = 0;
        char rb[64], tb[64], sb[64];
        ar49_fmt_float(rem, rb, sizeof(rb));
        ar49_fmt_float(monthly, tb, sizeof(tb));
        ar49_fmt_float(spent, sb, sizeof(sb));
        snprintf(plan_bar, sizeof(plan_bar), "plan:%s/%s/spent:%s", rb, tb, sb);
    }
    if (have_topup && topup_rem > 0) {
        char rb[64];
        ar49_fmt_float(topup_rem, rb, sizeof(rb));
        snprintf(topup_bar, sizeof(topup_bar), "topup:%s/%s/spent:0.0", rb, rb);
    }
    char *out = NULL;
    asprintf(&out, "true|%s|%s|%s|%s|%s|%s|%s|%s|%s", status,
             plan_name ? plan_name : "None", renews_at ? renews_at : "None",
             renews_display, sub_s, top_s, tot_s, plan_bar, topup_bar);
    return out;
}
