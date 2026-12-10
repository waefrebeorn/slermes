#include "hermes_json.h"
#include <stdio.h>
/*
 * port_nous_account_remaining.c — Port of hermes_cli/nous_account.py
 * coercion surface. Strict bool/int/float coercion.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: nac_coerce_bool @ hermes_cli/nous_account.py:_coerce_bool */
bool nac_coerce_bool(const char *value) {
    /* Python: bool only; else None. */
    if (!value) return false;
    return strcmp(value, "true") == 0;
}

/* PoP: nac_coerce_int @ hermes_cli/nous_account.py:_coerce_int */
long nac_coerce_int(const char *value) {
    /* Python: strict int, no bool. */
    if (!value) return -1;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value || *end != '\0') return -1;
    return v;
}

/* PoP: nac_coerce_float @ hermes_cli/nous_account.py:_coerce_float */
double nac_coerce_float(const char *value) {
    /* Python: strict float, no bool. */
    if (!value) return -1.0;
    char *end = NULL;
    double v = strtod(value, &end);
    if (end == value || *end != '\0') return -1.0;
    return v;
}

/* PoP: na_coerce_bool_json @ hermes_cli/nous_account.py:_coerce_bool */
/* fx = {"value": any} → "true"/"false"/"null" */
char *na_coerce_bool_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_BOOL) return strdup("null");
    return strdup(v->bool_val ? "true" : "false");
}

/* ── Fixture-shaped nous-account ports (batch 34) ──────────────────── */

/* PoP: na34_is_paid_json @ hermes_cli/nous_account.py:NousAccountState.is_paid */
/* fx = {"paid_service_access": bool|null} */
bool na34_is_paid_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "paid_service_access") : NULL;
    return v && v->type == JSON_BOOL && v->bool_val;
}

/* PoP: na34_policy_present_json @ hermes_cli/nous_account.py:nous_policy_present */
/* fx = {"access_token": str|null, "claims": {...}|null, "raises": bool}
 * → "true"/"false"/"null" */
char *na34_policy_present_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("null");
    const json_t *tv = fx ? json_obj_get(fx, "access_token") : NULL;
    bool nonblank = tv && tv->type == JSON_STRING && tv->str_val && tv->str_val[0];
    if (nonblank) {
        const char *q = tv->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        if (!*q) nonblank = false;
    }
    if (!nonblank) return strdup("null");
    const json_t *claims = fx ? json_obj_get(fx, "claims") : NULL;
    if (!claims || claims->type != JSON_OBJECT) return strdup("null");
    const json_t *pp = json_obj_get(claims, "policy_present");
    /* _coerce_bool: value if bool else None */
    if (pp && pp->type == JSON_BOOL) return strdup(pp->bool_val ? "true" : "false");
    return strdup("null");
}

/* PoP: na34_policy_notice_json @ hermes_cli/nous_account.py:nous_policy_notice */
/* fx = {"removed": bool, "present": bool|null} */
char *na34_policy_notice_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "removed") : NULL;
    const json_t *pv = fx ? json_obj_get(fx, "present") : NULL;
    bool removed = rv && rv->type == JSON_BOOL && rv->bool_val;
    bool present = pv && pv->type == JSON_BOOL && pv->bool_val;
    if (!removed || !present) return strdup("");
    return strdup("Your organization restricts which models are available \xe2\x80\x94 "
                   "models outside its policy are not listed.");
}

/* ---- batch64: Nous portal entitlement message ---- */

static void nf64_append(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    size_t l = strlen(s);
    if (p + l < cap) memcpy(out + p, s, l);
    p += l;
    if (p >= cap) p = cap - 1;
    out[p] = 0;
    *pos = p;
}

static const char *nf64_str(const json_t *o, const char *key) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : NULL;
}

static int nf64_bool(const json_t *o, const char *key) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    return v && v->type == JSON_BOOL && v->bool_val;
}

/* tri-state: -1 null/absent, 0 false, 1 true */
static int nf64_tristate(const json_t *o, const char *key) {
    const json_t *v = o ? json_obj_get(o, key) : NULL;
    if (!v || v->type == JSON_NULL) return -1;
    if (v->type == JSON_BOOL) return v->bool_val ? 1 : 0;
    return -1;
}

static void nf64_billing_url(const json_t *acct, char *out, size_t cap) {
    const char *base = acct ? nf64_str(acct, "portal_base_url") : NULL;
    int nonblank = 0;
    if (base) {
        for (const char *p = base; *p; p++) {
            if (*p != ' ' && *p != 9 && *p != 10 && *p != 13 && *p != 11 && *p != 12) { nonblank = 1; break; }
        }
    }
    const char *b = nonblank ? base : "https://portal.nousresearch.com";
    size_t end = strlen(b);
    while (end > 0 && b[end - 1] == '/') end--;
    size_t p = 0;
    if (end < cap) { memcpy(out, b, end); p = end; }
    snprintf(out + p, cap - p, "/billing");
}

static char *nf64_no_paid_message(const json_t *acct, const char *capability,
                                  const char *billing_url, int in_chat) {
    char *out = (char *)malloc(8192);
    if (!out) return strdup("");
    size_t pos = 0;
    out[0] = 0;
    if (nf64_bool(acct, "is_anonymous_tier")) {
        return strdup(in_chat ? "This needs a Nous account. Use /login to sign in."
                               : "This needs a Nous account. Run `hermes auth upgrade`.");
    }
    const json_t *access = json_obj_get(acct, "access_info");
    int has_access = access && access->type == JSON_OBJECT;
    int active = has_access ? nf64_tristate(access, "has_active_subscription") : -1;
    int paid = has_access ? nf64_tristate(access, "active_subscription_is_paid") : -1;
    /* credit detail */
    char credit[512];
    credit[0] = 0;
    {
        static const char *const labels[] = {"usable", "subscription", "purchased", NULL};
        static const char *const keys[] = {"total_usable_credits", "subscription_credits_remaining",
                                           "purchased_credits_remaining", NULL};
        char parts[448];
        parts[0] = 0;
        size_t pp = 0;
        int any = 0;
        for (int i = 0; labels[i]; i++) {
            const json_t *amt = has_access ? json_obj_get(access, keys[i]) : NULL;
            if (!amt || amt->type == JSON_NULL) continue;
            double d = 0;
            if (amt->type == JSON_NUMBER) d = amt->num_val;
            else if (amt->type == JSON_BOOL) d = amt->bool_val ? 1.0 : 0.0;
            else continue;
            char seg[128];
            snprintf(seg, sizeof seg, "%s%.2f", any ? ", " : "", d);
            /* python: f"{label} ${amount:.2f}" */
            char seg2[160];
            snprintf(seg2, sizeof seg2, "%s%s $%.2f", any ? ", " : "", labels[i], d);
            size_t l = strlen(seg2);
            if (pp + l < sizeof parts) { memcpy(parts + pp, seg2, l + 1); pp += l; }
            any = 1;
        }
        if (any) snprintf(credit, sizeof credit, " (%s)", parts);
    }
    if (has_access && nf64_bool(access, "member_spend_cap_exceeded")) {
        const json_t *capv = json_obj_get(access, "member_spend_cap_usd");
        const json_t *spentv = json_obj_get(access, "member_spend_usd");
        char cap_detail[256];
        cap_detail[0] = 0;
        int have_cap = capv && capv->type == JSON_NUMBER;
        int have_spent = spentv && spentv->type == JSON_NUMBER;
        if (have_cap && have_spent) {
            snprintf(cap_detail, sizeof cap_detail,
                     " Your organisation's per-member spend cap is $%.2f and you've spent $%.2f of it.",
                     capv->num_val, spentv->num_val);
        } else if (have_cap) {
            snprintf(cap_detail, sizeof cap_detail,
                     " Your organisation's per-member spend cap is $%.2f.", capv->num_val);
        }
        nf64_append(out, 8192, &pos, "Your Nous Portal access is paused because you've exceeded the per-member spend cap set by your organisation.");
        nf64_append(out, 8192, &pos, cap_detail);
        nf64_append(out, 8192, &pos, credit);
        nf64_append(out, 8192, &pos, " Ask your organisation admin to raise the member spend cap at ");
        nf64_append(out, 8192, &pos, billing_url);
        nf64_append(out, 8192, &pos, ", then run `hermes model` to refresh.");
        return out;
    }
    if (active == 1 && paid == 1) {
        nf64_append(out, 8192, &pos, "Your Nous Portal credits are exhausted");
        nf64_append(out, 8192, &pos, credit);
        nf64_append(out, 8192, &pos, ", so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Top up or renew credits at ");
        nf64_append(out, 8192, &pos, billing_url);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    if (active == 1 && paid == 0) {
        nf64_append(out, 8192, &pos, "Your current Nous Portal plan does not include paid service access, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Upgrade or add credits at ");
        nf64_append(out, 8192, &pos, billing_url);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    if (active == 0) {
        nf64_append(out, 8192, &pos, "Your Nous Portal account has no active subscription or usable credits");
        nf64_append(out, 8192, &pos, credit);
        nf64_append(out, 8192, &pos, ", so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Subscribe or add credits at ");
        nf64_append(out, 8192, &pos, billing_url);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    nf64_append(out, 8192, &pos, "Your Nous Portal account has no usable paid credits");
    nf64_append(out, 8192, &pos, credit);
    nf64_append(out, 8192, &pos, ", so ");
    nf64_append(out, 8192, &pos, capability);
    nf64_append(out, 8192, &pos, " is unavailable. Add credits or update billing at ");
    nf64_append(out, 8192, &pos, billing_url);
    nf64_append(out, 8192, &pos, ".");
    return out;
}

/* PoP: nf64_format_entitlement_json @ hermes_cli/nous_account.py:format_nous_portal_entitlement_message
 * fx = {account:null|{...}, capability, include_refresh_hint, coverage_category, in_chat} */
char *nf64_format_entitlement_json(const json_t *fx) {
    const json_t *acct = json_obj_get(fx, "account");
    int have_acct = acct && acct->type == JSON_OBJECT;
    const char *capability = nf64_str(fx, "capability");
    if (!capability) capability = "this feature";
    int in_chat = nf64_bool(fx, "in_chat");
    int include_hint = 1;
    {
        const json_t *hv = json_obj_get(fx, "include_refresh_hint");
        if (hv && hv->type == JSON_BOOL) include_hint = hv->bool_val;
    }
    if (have_acct && nf64_bool(acct, "is_anonymous_tier")) {
        return strdup(in_chat ? "This needs a Nous account. Use /login to sign in."
                               : "This needs a Nous account. Run `hermes auth upgrade`.");
    }
    char billing[1024];
    nf64_billing_url(have_acct ? acct : NULL, billing, sizeof billing);
    const json_t *cov = json_obj_get(fx, "coverage_category");
    int have_cov = cov && cov->type == JSON_STRING;
    if (have_acct) {
        if (have_cov) {
            if (nf64_bool(acct, "entitled_for")) return strdup("None");
            if (nf64_bool(acct, "tool_gateway_entitled")) {
                char *out = (char *)malloc(8192);
                if (!out) return strdup("");
                snprintf(out, 8192, "%s isn't included with your current Nous Portal access. Add credits or a subscription to enable it at %s.",
                         capability, billing);
                return out;
            }
        } else if (nf64_bool(acct, "tool_gateway_entitled")) {
            return strdup("None");
        }
    }
    char *out = (char *)malloc(8192);
    if (!out) return strdup("");
    size_t pos = 0;
    out[0] = 0;
    if (!have_acct) {
        nf64_append(out, 8192, &pos, "Hermes could not verify your Nous Portal entitlement, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Run `hermes model` to refresh your login, or check billing at ");
        nf64_append(out, 8192, &pos, billing);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    if (!nf64_bool(acct, "logged_in")) {
        if (nf64_bool(acct, "inference_credential_present")) {
            nf64_append(out, 8192, &pos, "Nous inference credentials are configured, but Hermes cannot verify your Nous Portal paid access for ");
            nf64_append(out, 8192, &pos, capability);
            nf64_append(out, 8192, &pos, ". Log in with `hermes model` to enable Portal-managed features. Billing and credits are managed at ");
            nf64_append(out, 8192, &pos, billing);
            nf64_append(out, 8192, &pos, ".");
            return out;
        }
        nf64_append(out, 8192, &pos, "Log in to Nous Portal to use ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, ": run `hermes model`. Billing and credits are managed at ");
        nf64_append(out, 8192, &pos, billing);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    int reign = nf64_tristate(acct, "paid_service_access");
    if (reign < 0) {
        nf64_append(out, 8192, &pos, "Hermes could not verify your Nous Portal paid access, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable.");
        const char *err = nf64_str(acct, "error");
        if (err && err[0] != 0) {
            nf64_append(out, 8192, &pos, " Account lookup failed: ");
            nf64_append(out, 8192, &pos, err);
            nf64_append(out, 8192, &pos, ".");
        }
        if (include_hint) nf64_append(out, 8192, &pos, " Run `hermes model` to refresh your session.");
        nf64_append(out, 8192, &pos, " Check billing at ");
        nf64_append(out, 8192, &pos, billing);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    const json_t *access = json_obj_get(acct, "access_info");
    const char *reason = (access && access->type == JSON_OBJECT) ? nf64_str(access, "reason") : NULL;
    if (reason && strcmp(reason, "account_missing") == 0) {
        nf64_append(out, 8192, &pos, "Hermes could not find a Nous Portal account or organisation for this login, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Run `hermes model` to authenticate again; if the problem persists, contact Nous support.");
        return out;
    }
    if ((reason && strcmp(reason, "no_usable_credits") == 0) || reign == 0) {
        char *msg = nf64_no_paid_message(acct, capability, billing, in_chat);
        if (include_hint && !nf64_bool(acct, "fresh")) {
            size_t l = strlen(msg);
            snprintf(msg + l, 8192 - l, " If you recently bought credits, run `hermes model` to refresh Hermes.");
        }
        return msg;
    }
    nf64_append(out, 8192, &pos, "Your Nous Portal account does not currently have paid service access, so ");
    nf64_append(out, 8192, &pos, capability);
    nf64_append(out, 8192, &pos, " is unavailable. Add credits or update billing at ");
    nf64_append(out, 8192, &pos, billing);
    nf64_append(out, 8192, &pos, ".");
    return out;
}

/* ---- batch65: Nous portal billing/topup URLs ---- */

static int nf65_nonblank_str(const char *s) {
    if (!s) return 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c != ' ' && c != 9 && c != 10 && c != 13 && c != 11 && c != 12) return 1;
    }
    return 0;
}

/* PoP: nf65_billing_url_json @ hermes_cli/nous_account.py:nous_portal_billing_url
 * fx = {account_null:bool, portal_base_url:str|null} */
char *nf65_billing_url_json(const json_t *fx) {
    char buf[1024];
    const json_t *acct = NULL;
    const json_t *an = json_obj_get(fx, "account_null");
    int account_null = (an && an->type == JSON_BOOL && an->bool_val);
    if (!account_null) acct = fx;
    nf64_billing_url(acct, buf, sizeof buf);
    return strdup(buf);
}

static void nf65_quote(char *out, size_t cap, const char *s) {
    /* urllib.parse.quote(s.strip(), safe=''): unreserved kept, rest %XX utf8 */
    size_t a = 0;
    size_t len = strlen(s);
    while (a < len && (s[a] == ' ' || s[a] == 9 || s[a] == 10 || s[a] == 13 || s[a] == 11 || s[a] == 12)) a++;
    while (len > a && (s[len - 1] == ' ' || s[len - 1] == 9 || s[len - 1] == 10 || s[len - 1] == 13 ||
                       s[len - 1] == 11 || s[len - 1] == 12)) len--;
    size_t p = 0;
    static const char HEX[] = "0123456789ABCDEF";
    for (size_t i = a; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        int unres = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                    c == '_' || c == '.' || c == '-' || c == '~';
        if (unres) {
            if (p + 1 < cap) out[p++] = (char)c;
        } else {
            if (p + 2 < cap) {
                out[p++] = '%';
                out[p++] = HEX[c >> 4];
                out[p++] = HEX[c & 15];
            }
        }
    }
    out[p] = 0;
}

/* PoP: nf65_topup_url_json @ hermes_cli/nous_account.py:nous_portal_topup_url
 * fx = {account_null:bool, portal_base_url:str|null, org_slug:str|null} */
char *nf65_topup_url_json(const json_t *fx) {
    char billing[1024];
    const json_t *an = json_obj_get(fx, "account_null");
    int account_null = (an && an->type == JSON_BOOL && an->bool_val);
    nf64_billing_url(account_null ? NULL : fx, billing, sizeof billing);
    size_t bl = strlen(billing);
    if (bl >= 8 && strcmp(billing + bl - 8, "/billing") == 0) billing[bl - 8] = 0;
    const char *slug = account_null ? NULL : nf64_str(fx, "org_slug");
    char *out = (char *)malloc(2048);
    if (!out) return strdup("");
    if (nf65_nonblank_str(slug)) {
        char q[1024];
        nf65_quote(q, sizeof q, slug);
        snprintf(out, 2048, "%s/orgs/%s/billing?topup=open", billing, q);
        return out;
    }
    snprintf(out, 2048, "%s/billing?topup=open", billing);
    return out;
}
