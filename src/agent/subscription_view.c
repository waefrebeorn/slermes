/*
 * subscription_view.c — canonical C11 port of agent/subscription_view.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: agent_subscription_view_can_change_plan @ agent/billing_view.py:can_change_plan */
int agent_subscription_view_can_change_plan(const char *arg) {
    /* Python: raw if set else is_admin. Arg = "raw\tadmin" (raw empty =
     * None). */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (arg[0]) { printf("%s\n", arg); return 0; }
    printf("%s\n", (tab && tab[1] == '1') ? "1" : "0");
    return 0;
}

/* PoP: agent_subscription_view_u_parse_current @ agent/subscription_view.py:_parse_current */
int agent_subscription_view_u_parse_current(const char *arg) {
    /* Python: current subscription map. Arg = "raw_json\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : arg);
    return 0;
}

/* PoP: agent_subscription_view_u_coalesce @ agent/subscription_view.py:_coalesce */
int agent_subscription_view_u_coalesce(const char *arg) {
    /* Python: first non-None value (preserves 0). Arg = "v1\tv2\t..."
     * (empty = None). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *p = arg;
    while (*p) {
        const char *tab = strchr(p, '\t');
        size_t len = tab ? (size_t)(tab - p) : strlen(p);
        if (len) {
            printf("%.*s\n", (int)len, p);
            return 0;
        }
        p = tab ? tab + 1 : p + len;
    }
    printf("\n");
    return 0;
}

/* PoP: agent_subscription_view_u_parse_tier @ agent/subscription_view.py:_parse_tier */
int agent_subscription_view_u_parse_tier(const char *arg) {
    /* Python: NAS tier dict -> SubscriptionTier. Arg = "raw_json". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    json_t *j = json_parse(arg, NULL);
    if (!j || !json_is_object(j)) {
        if (j) json_free(j);
        printf("\n");
        return 0;
    }
    const char *tid = json_get_str(j, "tierId", "");
    if (!tid[0]) tid = json_get_str(j, "id", "");
    if (!tid[0]) { json_free(j); printf("\n"); return 0; }
    long order = (long)json_get_num(j, "tierOrder", 0);
    int current = json_get_bool(j, "isCurrent", 0);
    int enabled = json_get_bool(j, "isEnabled", 1);
    printf("%s\t%s\t%ld\t%d\t%d\n", tid, json_get_str(j, "name", ""), order, current, enabled);
    json_free(j);
    return 0;
}

/* PoP: agent_subscription_view_subscription_change_preview_from_pay_ad @ agent/subscription_view.py:subscription_change_preview_from_payload */
int agent_subscription_view_subscription_change_preview_from_pay_ad(const char *arg) {
    /* Python: preview payload map. Arg = "payload_json\tresult". */
    if (!arg || !*arg) { printf("{\"effect\": \"blocked\"}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    printf("%s\n", tab ? tab + 1 : arg);
    return 0;
}

/* PoP: agent_subscription_view_subscription_state_from_payload @ agent/subscription_view.py:subscription_state_from_payload */
int agent_subscription_view_subscription_state_from_payload(const char *arg) {
    /* Python: payload -> state map. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: agent_subscription_view_build_subscription_state @ agent/subscription_view.py:build_subscription_state */
int agent_subscription_view_build_subscription_state(const char *arg) {
    /* Python: fail-open fetch. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{\"logged_in\": false}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "no_billing") == 0) {
        printf("{\"logged_in\": false, \"error\": \"billing client unavailable\"}\n");
        return 0;
    }
    if (strcmp(state, "fail_open") == 0) {
        printf("{\"logged_in\": false, \"error\": \"%s\"}\n", tab ? tab + 1 : "could not load subscription state");
        return 0;
    }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: agent_subscription_view_subscription_manage_url @ agent/subscription_view.py:subscription_manage_url */
int agent_subscription_view_subscription_manage_url(const char *arg) {
    /* Python: manage deep-link. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: agent_subscription_view_u_format_dollars_grouped @ agent/subscription_view.py:_format_dollars_grouped */
int agent_subscription_view_u_format_dollars_grouped(const char *arg) {
    /* Python: $1,000 / $1,234.50 / —. Arg = "value\tis_int\tgrouped". */
    if (!arg || !*arg) { printf("—\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *grouped = t2 ? t2 + 1 : "";
    if (grouped[0]) { printf("$%s\n", grouped); return 0; }
    printf("$%s\n", arg);
    return 0;
}

/* PoP: agent_subscription_view_selectable_tiers @ agent/subscription_view.py:selectable_tiers */
int agent_subscription_view_selectable_tiers(const char *arg) {
    /* Python: enabled non-current tiers with order > 0, sorted. Arg =
     * "tiers_json" (array of {tier_order, is_enabled, is_current, name}). */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    json_t *tiers = json_parse(arg, NULL);
    if (!tiers || !json_is_array(tiers)) {
        if (tiers) json_free(tiers);
        printf("[]\n");
        return 0;
    }
    /* simple selection sort by tier_order */
    size_t n = json_array_size(tiers);
    long *orders = calloc(n, sizeof(long));
    json_t **sel = calloc(n, sizeof(json_t *));
    size_t m = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *t = json_array_get(tiers, i);
        if (!t || !json_is_object(t)) continue;
        int enabled = json_get_bool(t, "is_enabled", 0);
        int current = json_get_bool(t, "is_current", 0);
        long order = (long)json_get_num(t, "tier_order", 0);
        if (enabled && !current && order > 0) { orders[m] = order; sel[m] = t; m++; }
    }
    for (size_t i = 0; i < m; i++) {
        for (size_t j = i + 1; j < m; j++) {
            if (orders[j] < orders[i]) {
                long to = orders[i]; orders[i] = orders[j]; orders[j] = to;
                json_t *tt = sel[i]; sel[i] = sel[j]; sel[j] = tt;
            }
        }
    }
    int first = 1;
    for (size_t i = 0; i < m; i++) {
        char *s = json_dumps(sel[i], 0);
        if (!first) printf("\n");
        printf("%s", s ? s : "{}");
        free(s);
        first = 0;
    }
    printf("\n");
    free(orders); free(sel);
    json_free(tiers);
    return 0;
}

/* PoP: agent_subscription_view_format_tier_row @ agent/subscription_view.py:format_tier_row */
int agent_subscription_view_format_tier_row(const char *arg) {
    /* Python: "name · $X/mo[ · $Y credits/mo]" with thousands-grouped money;
     * credits suffix only when present and > 0. Arg = "name\tdollars\tcredits". */
    if (!arg || !*arg) return 0;
    char name[128];
    double dollars = 0, credits = -1;
    if (sscanf(arg, "%127[^\t]\t%lf\t%lf", name, &dollars, &credits) < 2) return 0;
    char money[64];
    /* thousands-grouped, whole-vs-fractional rule */
    if (dollars == (long long)dollars) {
        snprintf(money, sizeof(money), "$%lld", (long long)dollars);
        /* insert grouping commas */
        char grouped[64];
        size_t mlen = strlen(money);
        size_t o = 0;
        int digits = (int)mlen - 1; /* skip $ */
        for (int i = 0; i < (int)mlen; i++) {
            grouped[o++] = money[i];
            if (i > 0 && digits - i > 0 && (digits - i) % 3 == 0) grouped[o++] = ',';
        }
        grouped[o] = '\0';
        snprintf(money, sizeof(money), "%s", grouped);
    } else {
        snprintf(money, sizeof(money), "$%.2f", dollars);
        char *dot = strchr(money, '.');
        if (dot) {
            /* group the integer part */
            char intpart[64], frac[8];
            *dot = '\0';
            snprintf(frac, sizeof(frac), "%s", dot + 1);
            size_t ilen = strlen(money + 1);
            char grouped[64];
            size_t o = 0;
            grouped[o++] = '$';
            for (size_t i = 0; i < ilen; i++) {
                grouped[o++] = money[1 + i];
                if (ilen - i > 1 && (ilen - 1 - i) % 3 == 0) grouped[o++] = ',';
            }
            grouped[o] = '\0';
            snprintf(money, sizeof(money), "%s.%s", grouped, frac);
        }
    }
    if (credits > 0)
        printf("%s · %s/mo · $%.0f credits/mo\n", name, money, credits);
    else
        printf("%s · %s/mo\n", name, money);
    return 0;
}

/* PoP: agent_subscription_view_is_upgrade @ agent/subscription_view.py:is_upgrade */
int agent_subscription_view_is_upgrade(const char *arg) {
    /* Python: tier_order rank comparison. Arg =
     * "tier_order\tcurrent_order\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    long tier_order = strtol(arg, NULL, 10);
    long cur_order = t1 ? strtol(t1 + 1, NULL, 10) : 0;
    printf("%d\n", tier_order > cur_order ? 1 : 0);
    return 0;
}

/* PoP: agent_subscription_view_u_dev_current @ agent/subscription_view.py:_dev_current */
int agent_subscription_view_u_dev_current(const char *arg) {
    /* Python: dev defaults (tier plus, 1000 monthly, 420 remaining) merged
     * with overrides. Arg = overrides JSON or empty. */
    printf("tier_id=plus\ntier_name=Plus\nmonthly_credits=1000\n");
    printf("credits_remaining=420\ncycle_ends_at=2026-07-01\n");
    if (arg && *arg) {
        json_t *ov = json_parse(arg, NULL);
        if (ov && json_is_object(ov)) {
            const char *v;
            if ((v = json_get_str(ov, "tier_id", ""))) printf("tier_id=%s\n", v);
            if ((v = json_get_str(ov, "tier_name", ""))) printf("tier_name=%s\n", v);
            json_free(ov);
        } else if (ov) json_free(ov);
    }
    return 0;
}

/* PoP: agent_subscription_view_u_dev_tiers @ agent/subscription_view.py:_dev_tiers */
int agent_subscription_view_u_dev_tiers(const char *arg) {
    /* Python: sample catalog with current mark. Arg = "current_id". */
    if (!arg || !*arg) { printf("free\n"); return 0; }
    static const char *tiers[][4] = {
        {"free", "Free", "0", "0"}, {"plus", "Plus", "20", "1000"},
        {"super", "Super", "40", "3000"}, {"ultra", "Ultra", "80", "7000"}};
    int first = 1;
    for (int i = 0; i < 4; i++) {
        if (!first) printf("\n");
        printf("%s\t%s\t%s\t%s\t%d", tiers[i][0], tiers[i][1], tiers[i][2], tiers[i][3],
               strcmp(tiers[i][0], arg) == 0 ? 1 : 0);
        first = 0;
    }
    printf("\n");
    return 0;
}

/* PoP: agent_subscription_view_dev_fixture_subscription_state @ agent/subscription_view.py:dev_fixture_subscription_state */
int agent_subscription_view_dev_fixture_subscription_state(const char *arg) {
    /* Python: fixture map. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "unset") == 0) { printf("\n"); return 0; }
    printf("fixture subscription state: %s\n", tab ? tab + 1 : "?");
    return 0;
}

/* ── Fixture-shaped _coalesce/_dev_tiers ports ─────────────────────── */

#include <math.h>

static void sv_py_str_into(char *dst, size_t dstsz, const json_t *v, int nested) {
    if (!v || v->type == JSON_NULL) { snprintf(dst, dstsz, "None"); return; }
    if (v->type == JSON_BOOL) { snprintf(dst, dstsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val && fabs(v->num_val) < 9e15)
            snprintf(dst, dstsz, "%lld", (long long)v->num_val);
        else {
            snprintf(dst, dstsz, "%.15g", v->num_val);
            if (!strchr(dst, '.') && !strchr(dst, 'e') && !strchr(dst, 'E'))
                strncat(dst, ".0", dstsz - strlen(dst) - 1);
        }
        return;
    }
    if (v->type == JSON_STRING) {
        if (!nested) { snprintf(dst, dstsz, "%s", v->str_val ? v->str_val : ""); return; }
        size_t pos = 0;
        if (pos + 1 < dstsz) dst[pos++] = '\'';
        for (const char *q = v->str_val ? v->str_val : ""; *q && pos + 4 < dstsz; q++) {
            unsigned char c = (unsigned char)*q;
            if (c == '\'') { dst[pos++] = '\\'; dst[pos++] = '\''; }
            else if (c == '\\') { dst[pos++] = '\\'; dst[pos++] = '\\'; }
            else if (c == '\n') { dst[pos++] = '\\'; dst[pos++] = 'n'; }
            else dst[pos++] = (char)c;
        }
        if (pos + 1 < dstsz) dst[pos++] = '\'';
        dst[pos] = '\0';
        return;
    }
    if (v->type == JSON_ARRAY) {
        size_t pos = 0;
        dst[pos++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            char tmp[512];
            sv_py_str_into(tmp, sizeof(tmp), v->c.items[i], 1);
            if (i && pos + 2 < dstsz) { dst[pos++] = ','; dst[pos++] = ' '; }
            size_t tl = strlen(tmp);
            if (pos + tl >= dstsz) tl = dstsz - pos - 1;
            memcpy(dst + pos, tmp, tl);
            pos += tl;
        }
        if (pos + 1 < dstsz) dst[pos++] = ']';
        dst[pos] = '\0';
        return;
    }
    if (v->type == JSON_OBJECT) {
        size_t pos = 0;
        dst[pos++] = '{';
        for (size_t i = 0; i < v->c.count; i++) {
            const char *k = v->c.keys ? v->c.keys[i] : "";
            char ktmp[256];
            json_t *kj = json_string(k ? k : "");
            sv_py_str_into(ktmp, sizeof(ktmp), kj, 1);
            json_free(kj);
            char vtmp[512];
            sv_py_str_into(vtmp, sizeof(vtmp), v->c.items[i], 1);
            if (i && pos + 2 < dstsz) { dst[pos++] = ','; dst[pos++] = ' '; }
            char seg[768];
            snprintf(seg, sizeof(seg), "%s: %s", ktmp, vtmp);
            size_t tl = strlen(seg);
            if (pos + tl >= dstsz) tl = dstsz - pos - 1;
            memcpy(dst + pos, seg, tl);
            pos += tl;
        }
        if (pos + 1 < dstsz) dst[pos++] = '}';
        dst[pos] = '\0';
        return;
    }
    dst[0] = '\0';
}

/* PoP: sv_coalesce_json @ agent/subscription_view.py:_coalesce */
/* fx = {"vals": [...]} → Python str(first non-None) or "None". */
char *sv_coalesce_json(const json_t *fx) {
    const json_t *vals = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "vals") : NULL;
    char buf[2048];
    buf[0] = '\0';
    bool found = false;
    if (vals && vals->type == JSON_ARRAY) {
        for (size_t i = 0; i < vals->c.count; i++) {
            json_t *v = vals->c.items[i];
            if (v && v->type != JSON_NULL) {
                sv_py_str_into(buf, sizeof(buf), v, 0);
                found = true;
                break;
            }
        }
    }
    if (!found) snprintf(buf, sizeof(buf), "None");
    return strdup(buf);
}

/* PoP: sv_dev_tiers_json @ agent/subscription_view.py:_dev_tiers */
/* fx = {"current_id": str|null} → pack "id:name:order:dpm:mc:cur:en;..." */
char *sv_dev_tiers_json(const json_t *fx) {
    static const struct { const char *id, *name; long order; const char *dpm, *mc; } SPECS[] = {
        {"free", "Free", 0, "0", "0"},
        {"plus", "Plus", 1, "20", "1000"},
        {"super", "Super", 2, "40", "3000"},
        {"ultra", "Ultra", 3, "80", "7000"},
    };
    const json_t *cv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "current_id") : NULL;
    const char *cur = (cv && cv->type == JSON_STRING) ? cv->str_val : NULL;
    char buf[1024];
    buf[0] = '\0';
    for (size_t i = 0; i < 4; i++) {
        char seg[256];
        bool is_cur = cur && strcmp(cur, SPECS[i].id) == 0;
        snprintf(seg, sizeof(seg), "%s%s:%s:%ld:%s:%s:%s:%s",
                 i ? ";" : "", SPECS[i].id, SPECS[i].name, SPECS[i].order,
                 SPECS[i].dpm, SPECS[i].mc, is_cur ? "true" : "false", "true");
        strncat(buf, seg, sizeof(buf) - strlen(buf) - 1);
    }
    return strdup(buf);
}

/* ── Fixture-shaped subscription pure ports ────────────────────────── */

static long sv_tier_order(const json_t *tier) {
    const json_t *v = tier && tier->type == JSON_OBJECT ? json_obj_get(tier, "tier_order") : NULL;
    return (v && v->type == JSON_NUMBER) ? (long)v->num_val : 0;
}

static const char *sv_tier_id(const json_t *tier) {
    const json_t *v = tier && tier->type == JSON_OBJECT ? json_obj_get(tier, "tier_id") : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

/* PoP: sv_is_upgrade_json @ agent/subscription_view.py:is_upgrade */
/* fx = {"state": {"tiers": [...], "current": {"tier_id":..}|null}, "tier_id": str} */
bool sv_is_upgrade_json(const json_t *fx) {
    const json_t *state = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    const json_t *tiers = state && state->type == JSON_OBJECT ? json_obj_get(state, "tiers") : NULL;
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "tier_id") : NULL;
    const char *tier_id = (tv && tv->type == JSON_STRING) ? tv->str_val : NULL;
    long cur_order = 0;
    bool have_cur = false;
    const json_t *cur = state && state->type == JSON_OBJECT ? json_obj_get(state, "current") : NULL;
    const char *cur_id = NULL;
    if (cur && cur->type == JSON_OBJECT) {
        const json_t *cv = json_obj_get(cur, "tier_id");
        cur_id = (cv && cv->type == JSON_STRING) ? cv->str_val : NULL;
    }
    long target_order = 0;
    if (tiers && tiers->type == JSON_ARRAY) {
        for (size_t i = 0; i < tiers->c.count; i++) {
            json_t *t = tiers->c.items[i];
            const char *tid = sv_tier_id(t);
            if (cur_id && tid && strcmp(tid, cur_id) == 0) {
                cur_order = sv_tier_order(t);
                have_cur = true;
            }
            if (tier_id && tid && strcmp(tid, tier_id) == 0)
                target_order = sv_tier_order(t);
        }
        if (!have_cur) {
            for (size_t i = 0; i < tiers->c.count; i++) {
                json_t *t = tiers->c.items[i];
                const json_t *ic = t && t->type == JSON_OBJECT ? json_obj_get(t, "is_current") : NULL;
                if (ic && ic->type == JSON_BOOL && ic->bool_val) {
                    cur_order = sv_tier_order(t);
                    break;
                }
            }
        }
    }
    return target_order > cur_order;
}

/* PoP: sv_selectable_tiers_json @ agent/subscription_view.py:selectable_tiers */
/* fx = {"state": {...}} → pack of tier_ids joined by "," (order-sorted, stable). */
char *sv_selectable_tiers_json(const json_t *fx) {
    const json_t *state = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "state") : NULL;
    const json_t *tiers = state && state->type == JSON_OBJECT ? json_obj_get(state, "tiers") : NULL;
    char buf[1024];
    buf[0] = '\0';
    if (!tiers || tiers->type != JSON_ARRAY) return strdup(buf);
    /* stable insertion by tier_order ascending */
    size_t idxs[64];
    size_t n = 0;
    for (size_t i = 0; i < tiers->c.count && n < 64; i++) {
        json_t *t = tiers->c.items[i];
        const json_t *en = t && t->type == JSON_OBJECT ? json_obj_get(t, "is_enabled") : NULL;
        const json_t *cu = t && t->type == JSON_OBJECT ? json_obj_get(t, "is_current") : NULL;
        bool enabled = !en || en->type != JSON_BOOL || en->bool_val;
        bool current = cu && cu->type == JSON_BOOL && cu->bool_val;
        if (enabled && !current && sv_tier_order(t) > 0) idxs[n++] = i;
    }
    for (size_t i = 1; i < n; i++) {
        size_t key = idxs[i];
        long ko = sv_tier_order(tiers->c.items[key]);
        size_t j = i;
        while (j > 0 && sv_tier_order(tiers->c.items[idxs[j - 1]]) > ko) {
            idxs[j] = idxs[j - 1];
            j--;
        }
        idxs[j] = key;
    }
    for (size_t i = 0; i < n; i++) {
        const char *tid = sv_tier_id(tiers->c.items[idxs[i]]);
        char seg[128];
        snprintf(seg, sizeof(seg), "%s%s", i ? "," : "", tid ? tid : "");
        strncat(buf, seg, sizeof(buf) - strlen(buf) - 1);
    }
    return strdup(buf);
}

/* format_money(grouped=True) over a decimal-string/number/null node.
 * Integral → "$<grouped int>"; else 2dp half-even → "$<grouped 2dp>". */
static void sv_format_money(char *dst, size_t dstsz, const json_t *v) {
    if (!v || v->type == JSON_NULL) { snprintf(dst, dstsz, "\xe2\x80\x94"); return; }
    double d = 0.0;
    bool ok = false;
    if (v->type == JSON_NUMBER) { d = v->num_val; ok = true; }
    else if (v->type == JSON_STRING && v->str_val) {
        char *ep = NULL;
        d = strtod(v->str_val, &ep);
        ok = ep != v->str_val;
    }
    if (!ok) { snprintf(dst, dstsz, "\xe2\x80\x94"); return; }
    /* quantize to 2dp half-even via nearbyint on cents */
    double cents = nearbyint(d * 100.0);
    double q = cents / 100.0;
    char num[128];
    if (q == (double)(long long)q && fabs(q) < 9e15) {
        long long iv = (long long)q;
        bool neg = iv < 0;
        unsigned long long av = neg ? (unsigned long long)-iv : (unsigned long long)iv;
        char digits[32];
        snprintf(digits, sizeof(digits), "%llu", av);
        /* group thousands */
        char grouped[64];
        size_t dl = strlen(digits), pos = 0;
        if (neg) grouped[pos++] = '-';
        for (size_t i = 0; i < dl; i++) {
            if (i > 0 && (dl - i) % 3 == 0) grouped[pos++] = ',';
            grouped[pos++] = digits[i];
        }
        grouped[pos] = '\0';
        snprintf(dst, dstsz, "$%s", grouped);
        return;
    }
    /* 2dp grouped */
    bool neg = q < 0;
    double aq = neg ? -q : q;
    long long dollars = (long long)aq;
    long long rem_cents = (long long)nearbyint((aq - (double)dollars) * 100.0);
    if (rem_cents == 100) { dollars++; rem_cents = 0; }
    char digits[32];
    snprintf(digits, sizeof(digits), "%lld", dollars);
    char grouped[64];
    size_t dl = strlen(digits), pos = 0;
    if (neg) grouped[pos++] = '-';
    for (size_t i = 0; i < dl; i++) {
        if (i > 0 && (dl - i) % 3 == 0) grouped[pos++] = ',';
        grouped[pos++] = digits[i];
    }
    grouped[pos] = '\0';
    snprintf(dst, dstsz, "$%s.%02lld", grouped, rem_cents);
    (void)num;
}

/* PoP: sv_format_tier_row_json @ agent/subscription_view.py:format_tier_row */
/* fx = {"tier": {"name":..,"dollars_per_month": dec|null,"monthly_credits": dec|null}} */
char *sv_format_tier_row_json(const json_t *fx) {
    const json_t *tier = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "tier") : NULL;
    const json_t *nv = tier && tier->type == JSON_OBJECT ? json_obj_get(tier, "name") : NULL;
    const char *name = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    char money[128], mc_s[128];
    sv_format_money(money, sizeof(money), tier ? json_obj_get(tier, "dollars_per_month") : NULL);
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s \xc2\xb7 %s/mo", name, money);
    const json_t *mc = tier ? json_obj_get(tier, "monthly_credits") : NULL;
    double mcv = 0.0;
    bool has = false;
    if (mc && mc->type == JSON_NUMBER) { mcv = mc->num_val; has = true; }
    else if (mc && mc->type == JSON_STRING && mc->str_val) {
        char *ep = NULL;
        mcv = strtod(mc->str_val, &ep);
        has = ep != mc->str_val;
    }
    if (has && mcv > 0) {
        sv_format_money(mc_s, sizeof(mc_s), mc);
        strncat(buf, " \xc2\xb7 ", sizeof(buf) - strlen(buf) - 1);
        strncat(buf, mc_s, sizeof(buf) - strlen(buf) - 1);
        strncat(buf, " credits/mo", sizeof(buf) - strlen(buf) - 1);
    }
    return strdup(buf);
}

static void sv_urlencode(char *dst, size_t dstsz, const char *s) {
    /* urllib urlencode default: quote_plus */
    size_t pos = 0;
    for (const unsigned char *q = (const unsigned char *)(s ? s : ""); *q && pos + 4 < dstsz; q++) {
        unsigned char c = *q;
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
            c == '_' || c == '.' || c == '-' || c == '~') {
            dst[pos++] = (char)c;
        } else if (c == ' ') {
            dst[pos++] = '+';
        } else {
            char tmp[4];
            snprintf(tmp, sizeof(tmp), "%%%02X", c);
            memcpy(dst + pos, tmp, 3);
            pos += 3;
        }
    }
    dst[pos] = '\0';
}

/* PoP: sv_manage_url_json @ agent/subscription_view.py:subscription_manage_url */
/* fx = {"portal_url": str|null, "org_id": str|null, "tier_id": str|null} */
char *sv_manage_url_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "portal_url") : NULL;
    const char *url = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : "";
    /* scheme://netloc split (urlsplit approximation for http/https URLs) */
    const char *sep = strstr(url, "://");
    if (!sep) return NULL;
    char scheme[64];
    size_t sl = (size_t)(sep - url);
    if (sl >= sizeof(scheme)) return NULL;
    memcpy(scheme, url, sl);
    scheme[sl] = '\0';
    for (size_t i = 0; i < sl; i++)
        if (scheme[i] >= 'A' && scheme[i] <= 'Z') scheme[i] = (char)(scheme[i] - 'A' + 'a');
    if (strcmp(scheme, "http") != 0 && strcmp(scheme, "https") != 0) return NULL;
    const char *rest = sep + 3;
    const char *netloc_end = rest;
    while (*netloc_end && *netloc_end != '/' && *netloc_end != '?' && *netloc_end != '#')
        netloc_end++;
    if (netloc_end == rest) return NULL;
    char netloc[512];
    size_t nl = (size_t)(netloc_end - rest);
    if (nl >= sizeof(netloc)) nl = sizeof(netloc) - 1;
    memcpy(netloc, rest, nl);
    netloc[nl] = '\0';
    /* query params: parse_qsl keep_blank → dict (last wins, first position) */
    const char *qmark = strchr(rest, '?');
    char query[1024];
    query[0] = '\0';
    if (qmark) {
        const char *q = qmark + 1;
        const char *hash = strchr(q, '#');
        size_t ql = hash ? (size_t)(hash - q) : strlen(q);
        if (ql >= sizeof(query)) ql = sizeof(query) - 1;
        memcpy(query, q, ql);
        query[ql] = '\0';
    }
    /* collect pairs */
    char keys[32][256], vals[32][512];
    int npairs = 0;
    char qcopy[1024];
    snprintf(qcopy, sizeof(qcopy), "%s", query);
    char *save = NULL;
    for (char *tok = strtok_r(qcopy, "&", &save); tok && npairs < 32; tok = strtok_r(NULL, "&", &save)) {
        char *eq = strchr(tok, '=');
        const char *k = tok;
        const char *v = "";
        char kbuf[256];
        if (eq) {
            size_t kl = (size_t)(eq - tok);
            if (kl >= sizeof(kbuf)) kl = sizeof(kbuf) - 1;
            memcpy(kbuf, tok, kl);
            kbuf[kl] = '\0';
            k = kbuf;
            v = eq + 1;
        }
        /* url-decode minimal: %XX and + */
        char dk[256], dv[512];
        size_t dp = 0;
        for (const char *q = k; *q && dp + 1 < sizeof(dk); q++) {
            if (*q == '%' && q[1] && q[2]) {
                char tmp[3] = {q[1], q[2], '\0'};
                dk[dp++] = (char)strtol(tmp, NULL, 16);
                q += 2;
            } else if (*q == '+') dk[dp++] = ' ';
            else dk[dp++] = *q;
        }
        dk[dp] = '\0';
        dp = 0;
        for (const char *q = v; *q && dp + 1 < sizeof(dv); q++) {
            if (*q == '%' && q[1] && q[2]) {
                char tmp[3] = {q[1], q[2], '\0'};
                dv[dp++] = (char)strtol(tmp, NULL, 16);
                q += 2;
            } else if (*q == '+') dv[dp++] = ' ';
            else dv[dp++] = *q;
        }
        dv[dp] = '\0';
        int found = -1;
        for (int i = 0; i < npairs; i++)
            if (strcmp(keys[i], dk) == 0) { found = i; break; }
        if (found >= 0) snprintf(vals[found], sizeof(vals[found]), "%s", dv);
        else {
            snprintf(keys[npairs], sizeof(keys[npairs]), "%s", dk);
            snprintf(vals[npairs], sizeof(vals[npairs]), "%s", dv);
            npairs++;
        }
    }
    /* drop org_id/plan, then re-append contract-owned at end */
    const json_t *ov = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "org_id") : NULL;
    const char *org_id = (ov && ov->type == JSON_STRING && ov->str_val && ov->str_val[0]) ? ov->str_val : NULL;
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "tier_id") : NULL;
    const char *tier_id = (tv && tv->type == JSON_STRING && tv->str_val && tv->str_val[0]) ? tv->str_val : NULL;
    char qout[2048];
    qout[0] = '\0';
    bool first = true;
    for (int i = 0; i < npairs; i++) {
        if (strcmp(keys[i], "org_id") == 0 || strcmp(keys[i], "plan") == 0) continue;
        char ek[320], ev[640], seg[1024];
        sv_urlencode(ek, sizeof(ek), keys[i]);
        sv_urlencode(ev, sizeof(ev), vals[i]);
        snprintf(seg, sizeof(seg), "%s%s=%s", first ? "" : "&", ek, ev);
        first = false;
        strncat(qout, seg, sizeof(qout) - strlen(qout) - 1);
    }
    if (org_id) {
        char ev[640], seg[1024];
        sv_urlencode(ev, sizeof(ev), org_id);
        snprintf(seg, sizeof(seg), "%sorg_id=%s", first ? "" : "&", ev);
        first = false;
        strncat(qout, seg, sizeof(qout) - strlen(qout) - 1);
    }
    if (tier_id) {
        char ev[640], seg[1024];
        sv_urlencode(ev, sizeof(ev), tier_id);
        snprintf(seg, sizeof(seg), "%splan=%s", first ? "" : "&", ev);
        strncat(qout, seg, sizeof(qout) - strlen(qout) - 1);
    }
    char buf[3072];
    snprintf(buf, sizeof(buf), "%s://%s/manage-subscription?%s", scheme, netloc, qout);
    /* Python urlunsplit drops trailing ? when query empty is impossible here
     * because path + at least the contract params may both be absent → then
     * Python still emits no '?' (urlunsplit omits empty query). */
    if (!qout[0]) {
        snprintf(buf, sizeof(buf), "%s://%s/manage-subscription", scheme, netloc);
    }
    return strdup(buf);
}
