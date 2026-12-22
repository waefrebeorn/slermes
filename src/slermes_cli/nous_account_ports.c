#include "slermes_json.h"
#include <stdio.h>
/*
 * port_nous_account_remaining.c — Port of slermes_cli/nous_account.py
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

/* PoP: nac_coerce_bool @ slermes_cli/nous_account.py:_coerce_bool */
bool nac_coerce_bool(const char *value) {
    /* Python: bool only; else None. */
    if (!value) return false;
    return strcmp(value, "true") == 0;
}

/* PoP: nac_coerce_int @ slermes_cli/nous_account.py:_coerce_int */
long nac_coerce_int(const char *value) {
    /* Python: strict int, no bool. */
    if (!value) return -1;
    char *end = NULL;
    long v = strtol(value, &end, 10);
    if (end == value || *end != '\0') return -1;
    return v;
}

/* PoP: nac_coerce_float @ slermes_cli/nous_account.py:_coerce_float */
double nac_coerce_float(const char *value) {
    /* Python: strict float, no bool. */
    if (!value) return -1.0;
    char *end = NULL;
    double v = strtod(value, &end);
    if (end == value || *end != '\0') return -1.0;
    return v;
}

/* PoP: na_coerce_bool_json @ slermes_cli/nous_account.py:_coerce_bool */
/* fx = {"value": any} → "true"/"false"/"null" */
char *na_coerce_bool_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "value") : NULL;
    if (!v || v->type != JSON_BOOL) return strdup("null");
    return strdup(v->bool_val ? "true" : "false");
}

/* ── Fixture-shaped nous-account ports (batch 34) ──────────────────── */

/* PoP: na34_is_paid_json @ slermes_cli/nous_account.py:NousAccountState.is_paid */
/* fx = {"paid_service_access": bool|null} */
bool na34_is_paid_json(const json_t *fx) {
    const json_t *v = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "paid_service_access") : NULL;
    return v && v->type == JSON_BOOL && v->bool_val;
}

/* PoP: na34_policy_present_json @ slermes_cli/nous_account.py:nous_policy_present */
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

/* PoP: na34_policy_notice_json @ slermes_cli/nous_account.py:nous_policy_notice */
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
                               : "This needs a Nous account. Run `slermes auth upgrade`.");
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
        nf64_append(out, 8192, &pos, ", then run `slermes model` to refresh.");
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

/* PoP: nf64_format_entitlement_json @ slermes_cli/nous_account.py:format_nous_portal_entitlement_message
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
                               : "This needs a Nous account. Run `slermes auth upgrade`.");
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
        nf64_append(out, 8192, &pos, "Slermes could not verify your Nous Portal entitlement, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Run `slermes model` to refresh your login, or check billing at ");
        nf64_append(out, 8192, &pos, billing);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    if (!nf64_bool(acct, "logged_in")) {
        if (nf64_bool(acct, "inference_credential_present")) {
            nf64_append(out, 8192, &pos, "Nous inference credentials are configured, but Slermes cannot verify your Nous Portal paid access for ");
            nf64_append(out, 8192, &pos, capability);
            nf64_append(out, 8192, &pos, ". Log in with `slermes model` to enable Portal-managed features. Billing and credits are managed at ");
            nf64_append(out, 8192, &pos, billing);
            nf64_append(out, 8192, &pos, ".");
            return out;
        }
        nf64_append(out, 8192, &pos, "Log in to Nous Portal to use ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, ": run `slermes model`. Billing and credits are managed at ");
        nf64_append(out, 8192, &pos, billing);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    int reign = nf64_tristate(acct, "paid_service_access");
    if (reign < 0) {
        nf64_append(out, 8192, &pos, "Slermes could not verify your Nous Portal paid access, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable.");
        const char *err = nf64_str(acct, "error");
        if (err && err[0] != 0) {
            nf64_append(out, 8192, &pos, " Account lookup failed: ");
            nf64_append(out, 8192, &pos, err);
            nf64_append(out, 8192, &pos, ".");
        }
        if (include_hint) nf64_append(out, 8192, &pos, " Run `slermes model` to refresh your session.");
        nf64_append(out, 8192, &pos, " Check billing at ");
        nf64_append(out, 8192, &pos, billing);
        nf64_append(out, 8192, &pos, ".");
        return out;
    }
    const json_t *access = json_obj_get(acct, "access_info");
    const char *reason = (access && access->type == JSON_OBJECT) ? nf64_str(access, "reason") : NULL;
    if (reason && strcmp(reason, "account_missing") == 0) {
        nf64_append(out, 8192, &pos, "Slermes could not find a Nous Portal account or organisation for this login, so ");
        nf64_append(out, 8192, &pos, capability);
        nf64_append(out, 8192, &pos, " is unavailable. Run `slermes model` to authenticate again; if the problem persists, contact Nous support.");
        return out;
    }
    if ((reason && strcmp(reason, "no_usable_credits") == 0) || reign == 0) {
        char *msg = nf64_no_paid_message(acct, capability, billing, in_chat);
        if (include_hint && !nf64_bool(acct, "fresh")) {
            size_t l = strlen(msg);
            snprintf(msg + l, 8192 - l, " If you recently bought credits, run `slermes model` to refresh Slermes.");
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

/* PoP: nf65_billing_url_json @ slermes_cli/nous_account.py:nous_portal_billing_url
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

/* PoP: nf65_topup_url_json @ slermes_cli/nous_account.py:nous_portal_topup_url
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

/* ---- batch66: nous_account pure helpers ---- */

extern char *auth51_parse_iso_timestamp_json(const json_t *fx);

static void nf66_strip_lower(char *out, size_t cap, const char *s) {
    size_t len = strlen(s);
    size_t a = 0;
    while (a < len && (s[a] == ' ' || s[a] == 9 || s[a] == 10 || s[a] == 13 || s[a] == 11 || s[a] == 12)) a++;
    while (len > a && (s[len - 1] == ' ' || s[len - 1] == 9 || s[len - 1] == 10 || s[len - 1] == 13 ||
                       s[len - 1] == 11 || s[len - 1] == 12)) len--;
    size_t p = 0;
    for (size_t i = a; i < len && p + 1 < cap; i++) {
        char c = s[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        out[p++] = c;
    }
    out[p] = 0;
}

static double nf66_epoch_or0(const json_t *v) {
    json_t *wrap = json_object();
    if (v) json_set(wrap, "value", json_copy(v));
    char *r = auth51_parse_iso_timestamp_json(wrap);
    json_free(wrap);
    if (!r || strcmp(r, "None") == 0) { free(r); return 0.0; }
    double d = strtod(r, NULL);
    free(r);
    return d;
}

/* PoP: nf66_coerce_str_json @ slermes_cli/nous_account.py:_coerce_str
 * fx = {value:any} -> the string itself when a nonempty str, else "None" */
char *nf66_coerce_str_json(const json_t *fx) {
    const json_t *v = fx ? json_obj_get(fx, "value") : NULL;
    if (v && v->type == JSON_STRING && v->str_val && v->str_val[0] != 0) {
        return strdup(v->str_val);
    }
    return strdup("None");
}

/* PoP: nf66_parse_iso_json @ slermes_cli/nous_account.py:_parse_iso_timestamp
 * fx = {value:any} -> epoch float string or "None". The python fn uses
 * datetime.fromisoformat(text).timestamp(): NAIVE datetimes (no offset/Z)
 * are interpreted in LOCAL time, unlike the auth51 UTC-crude port. Recompute
 * the local offset for naive inputs and re-render through auth51. */
static int nf66_is_naive_iso(const char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == 9 || s[len - 1] == 10 || s[len - 1] == 13)) len--;
    if (len == 0) return 0;
    if (s[len - 1] == 'Z' || s[len - 1] == 'z') return 0;
    for (size_t i = 10; i + 1 < len; i++) {
        if ((s[i] == '+' || s[i] == '-') && s[i + 1] >= '0' && s[i + 1] <= '9') return 0;
    }
    return 1;
}

char *nf66_parse_iso_json(const json_t *fx) {
    char *r = auth51_parse_iso_timestamp_json(fx);
    if (!r || strcmp(r, "None") == 0) return r ? r : strdup("None");
    const json_t *vv = fx ? json_obj_get(fx, "value") : NULL;
    const char *raw = (vv && vv->type == JSON_STRING && vv->str_val) ? vv->str_val : NULL;
    if (!raw || !nf66_is_naive_iso(raw)) return r;
    int Y = 0, Mo = 0, D = 0, H = 0, Mi = 0, S = 0;
    const char *p = raw;
    while (*p == ' ' || *p == 9 || *p == 10 || *p == 13) p++;
    if (sscanf(p, "%d-%d-%d", &Y, &Mo, &D) != 3) { free(r); return strdup("None"); }
    const char *tp = strchr(p, 'T');
    if (tp) sscanf(tp + 1, "%d:%d:%d", &H, &Mi, &S);
    struct tm tmv;
    memset(&tmv, 0, sizeof tmv);
    tmv.tm_year = Y - 1900;
    tmv.tm_mon = Mo - 1;
    tmv.tm_mday = D;
    tmv.tm_hour = H;
    tmv.tm_min = Mi;
    tmv.tm_sec = S;
    tmv.tm_isdst = -1;
    struct tm tm_utc = tmv;
    time_t local_t = mktime(&tmv);
    time_t utc_t = timegm(&tm_utc);
    if (local_t == (time_t)-1 || utc_t == (time_t)-1) { free(r); return strdup("None"); }
    double delta = difftime(local_t, utc_t);
    double utc_epoch = strtod(r, NULL);
    double local_epoch = utc_epoch + delta;
    free(r);
    time_t lt = (time_t)local_epoch;
    double frac = local_epoch - (double)lt;
    long long us = (long long)(frac * 1000000.0 + 0.5);
    if (us >= 1000000) { us = 0; lt += 1; }
    struct tm *gm = gmtime(&lt);
    if (!gm) return strdup("None");
    char iso[64];
    if (us > 0) {
        snprintf(iso, sizeof iso, "%04d-%02d-%02dT%02d:%02d:%02d.%06lld+00:00",
                 gm->tm_year + 1900, gm->tm_mon + 1, gm->tm_mday,
                 gm->tm_hour, gm->tm_min, gm->tm_sec, us);
    } else {
        snprintf(iso, sizeof iso, "%04d-%02d-%02dT%02d:%02d:%02d+00:00",
                 gm->tm_year + 1900, gm->tm_mon + 1, gm->tm_mday,
                 gm->tm_hour, gm->tm_min, gm->tm_sec);
    }
    json_t *wrap = json_object();
    json_set(wrap, "value", json_string(iso));
    char *out = auth51_parse_iso_timestamp_json(wrap);
    json_free(wrap);
    return out ? out : strdup("None");
}

/* PoP: nf66_portal_base_url_json @ slermes_cli/nous_account.py:_portal_base_url
 * fx = {state:{portal_base_url}, env_override:str|null} */
char *nf66_portal_base_url_json(const json_t *fx) {
    const char *env = nf64_str(fx, "env_override");
    const char *value = NULL;
    const json_t *state = json_obj_get(fx, "state");
    const char *from_state = state ? nf64_str(state, "portal_base_url") : NULL;
    value = (env && env[0] != 0) ? env : from_state;
    if (!nf65_nonblank_str(value)) return strdup("None");
    /* value.strip().rstrip("/") */
    const char *p = value;
    while (*p == ' ' || *p == 9 || *p == 10 || *p == 13 || *p == 11 || *p == 12) p++;
    size_t len = strlen(p);
    while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == 9 || p[len - 1] == 10 || p[len - 1] == 13 ||
                       p[len - 1] == 11 || p[len - 1] == 12)) len--;
    while (len > 0 && p[len - 1] == '/') len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("None");
    memcpy(out, p, len);
    out[len] = 0;
    return out;
}

static void nf66_str_or_empty(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) return;
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { if (v->bool_val) snprintf(out, cap, "True"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == 0.0) return;
        long long iv = (long long)d;
        if ((double)iv == d && d > -9.0e15 && d < 9.0e15) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
}

/* PoP: nf66_pool_entry_oauth_json @ slermes_cli/nous_account.py:_pool_entry_is_portal_oauth
 * fx = {entry:{access_token, auth_type, refresh_token}} */
char *nf66_pool_entry_oauth_json(const json_t *fx) {
    const json_t *e = json_obj_get(fx, "entry");
    const char *at = nf64_str(e, "access_token");
    if (!nf65_nonblank_str(at)) return strdup("False");
    char buf[256];
    nf66_str_or_empty(buf, sizeof buf, e ? json_obj_get(e, "auth_type") : NULL);
    char low[256];
    nf66_strip_lower(low, sizeof low, buf);
    const json_t *rt = e ? json_obj_get(e, "refresh_token") : NULL;
    int rt_truthy = 0;
    if (rt) {
        if (rt->type == JSON_STRING && rt->str_val && rt->str_val[0] != 0) rt_truthy = 1;
        else if (rt->type == JSON_BOOL && rt->bool_val) rt_truthy = 1;
        else if (rt->type == JSON_NUMBER && rt->num_val != 0.0) rt_truthy = 1;
    }
    if (strncmp(low, "oauth", 5) == 0 || rt_truthy) return strdup("True");
    return strdup("False");
}

/* PoP: nf66_select_pool_entry_json @ slermes_cli/nous_account.py:_select_nous_pool_entry
 * fx = {pool_present:bool, has_credentials:bool, load_raises:bool, entries:[{id,...}]}
 * Renders the winning entry id, or "None". */
char *nf66_select_pool_entry_json(const json_t *fx) {
    const json_t *rz = json_obj_get(fx, "load_raises");
    if (rz && rz->type == JSON_BOOL && rz->bool_val) return strdup("None");
    const json_t *pp = json_obj_get(fx, "pool_present");
    const json_t *hc = json_obj_get(fx, "has_credentials");
    if (!(pp && pp->type == JSON_BOOL && pp->bool_val)) return strdup("None");
    if (!(hc && hc->type == JSON_BOOL && hc->bool_val)) return strdup("None");
    const json_t *entries = json_obj_get(fx, "entries");
    if (!entries || entries->type != JSON_ARRAY || entries->c.count == 0) return strdup("None");
    const json_t *best = NULL;
    double best_a = 0, best_e = 0;
    long long best_negp = 0;
    int have = 0;
    for (size_t i = 0; i < entries->c.count; i++) {
        const json_t *e = entries->c.items[i];
        if (!e || e->type != JSON_OBJECT) continue;
        double a = nf66_epoch_or0(json_obj_get(e, "agent_key_expires_at"));
        double ex = nf66_epoch_or0(json_obj_get(e, "expires_at"));
        const json_t *pr = json_obj_get(e, "priority");
        long long piv = 0;
        if (pr && pr->type == JSON_NUMBER) piv = (long long)pr->num_val;
        else if (pr && pr->type == JSON_BOOL) piv = pr->bool_val ? 1 : 0;
        long long negp = -piv;
        if (!have || a > best_a || (a == best_a && (ex > best_e || (ex == best_e && negp > best_negp)))) {
            best = e;
            best_a = a;
            best_e = ex;
            best_negp = negp;
            have = 1;
        }
    }
    if (!best) return strdup("None");
    const char *id = nf64_str(best, "id");
    return strdup(id ? id : "None");
}

/* ---- batch67: entitlement predicates + subscription coercion + error info ---- */

static int nf67_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static int nf67_is_true(const json_t *v) {
    return v && v->type == JSON_BOOL && v->bool_val;
}

/* PoP: nf67_entitled_json @ NousPortalAccountInfo.tool_gateway_entitled
 * fx = {paid_service_access:bool|null, tool_access:{enabled:any}|null} */
char *nf67_entitled_json(const json_t *fx) {
    if (nf67_is_true(json_obj_get(fx, "paid_service_access"))) return strdup("True");
    const json_t *ta = json_obj_get(fx, "tool_access");
    if (ta && ta->type == JSON_OBJECT && nf67_truthy(json_obj_get(ta, "enabled"))) {
        return strdup("True");
    }
    return strdup("False");
}

/* PoP: nf67_entitled_for_json @ NousPortalAccountInfo.tool_gateway_entitled_for
 * fx = {paid_service_access, tool_access:{enabled, coverage:{cat:bool}}, category} */
char *nf67_entitled_for_json(const json_t *fx) {
    if (nf67_is_true(json_obj_get(fx, "paid_service_access"))) return strdup("True");
    const json_t *ta = json_obj_get(fx, "tool_access");
    const char *cat = nf64_str(fx, "category");
    if (ta && ta->type == JSON_OBJECT && nf67_truthy(json_obj_get(ta, "enabled")) && cat) {
        const json_t *cov = json_obj_get(ta, "coverage");
        if (cov && cov->type == JSON_OBJECT && nf67_is_true(json_obj_get(cov, cat))) {
            return strdup("True");
        }
    }
    return strdup("False");
}

static void nf67_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c == 8) rep = "\\b";
        else if (c == 12) rep = "\\f";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static void nf67_fmt_float(char *out, size_t cap, double d) {
    if (d != d) { snprintf(out, cap, "nan"); return; }
    if (d > 1.7976931348623157e308) { snprintf(out, cap, "inf"); return; }
    if (d < -1.7976931348623157e308) { snprintf(out, cap, "-inf"); return; }
    long long iv = (long long)d;
    if ((double)iv == d && d > -1.0e16 && d < 1.0e16) {
        snprintf(out, cap, "%lld.0", iv);
        return;
    }
    snprintf(out, cap, "%.17g", d);
}

/* python int(v) for strings: strip, sign, digits with single underscores between */
static int nf67_py_int_str(const char *s, long long *out) {
    const char *p = s;
    while (*p == ' ' || *p == 9 || *p == 10 || *p == 13 || *p == 11 || *p == 12) p++;
    const char *e = p + strlen(p);
    while (e > p && (e[-1] == ' ' || e[-1] == 9 || e[-1] == 10 || e[-1] == 13 || e[-1] == 11 || e[-1] == 12)) e--;
    if (e <= p) return 0;
    int neg = 0;
    if (*p == '+' || *p == '-') { neg = (*p == '-'); p++; }
    if (p >= e) return 0;
    long long v = 0;
    int digits = 0;
    int prev_us = 1;
    for (const char *q = p; q < e; q++) {
        if (*q >= '0' && *q <= '9') {
            if (digits > 17) return 0;
            v = v * 10 + (*q - '0');
            digits++;
            prev_us = 0;
        } else if (*q == '_') {
            if (prev_us) return 0;
            prev_us = 1;
        } else {
            return 0;
        }
    }
    if (digits == 0 || prev_us) return 0;
    *out = neg ? -v : v;
    return 1;
}

/* _coerce_num(v, int): None/bool -> null */
static int nf67_coerce_int(const json_t *v, long long *out) {
    if (!v || v->type == JSON_NULL || v->type == JSON_BOOL) return 0;
    if (v->type == JSON_NUMBER) { *out = (long long)v->num_val; return 1; }
    if (v->type == JSON_STRING && v->str_val) return nf67_py_int_str(v->str_val, out);
    return 0;
}

/* _coerce_num(v, float): None/bool -> null; float(str) via underscore-stripped strtod */
static int nf67_coerce_float(const json_t *v, double *out) {
    if (!v || v->type == JSON_NULL || v->type == JSON_BOOL) return 0;
    if (v->type == JSON_NUMBER) { *out = v->num_val; return 1; }
    if (v->type == JSON_STRING && v->str_val) {
        char clean[256];
        size_t ci = 0;
        for (const char *p = v->str_val; *p && ci + 1 < sizeof clean; p++) {
            if (*p != '_') clean[ci++] = *p;
        }
        clean[ci] = 0;
        /* python float() strips surrounding whitespace */
        char *p = clean;
        while (*p == ' ' || *p == 9 || *p == 10 || *p == 13 || *p == 11 || *p == 12) p++;
        if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) return 0;
        char *end = NULL;
        double d = strtod(p, &end);
        if (end == p) return 0;
        while (*end == ' ' || *end == 9 || *end == 10 || *end == 13 || *end == 11 || *end == 12) end++;
        if (*end != 0) return 0;
        *out = d;
        return 1;
    }
    return 0;
}

static void nf67_field_str(char *out, size_t cap, size_t *pos, const char *key, const json_t *v, int first) {
    char kb[128];
    size_t p = *pos;
    if (!first && p + 2 < cap) { out[p++] = ','; out[p++] = ' '; }
    snprintf(kb, sizeof kb, "\"%s\": ", key);
    size_t l = strlen(kb);
    if (p + l < cap) { memcpy(out + p, kb, l); p += l; }
    if (v && v->type == JSON_STRING && v->str_val && v->str_val[0] != 0) {
        nf67_escape(out, cap, &p, v->str_val);
    } else {
        if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
    }
    out[p] = 0;
    *pos = p;
}

/* PoP: nf67_subscription_json @ slermes_cli/nous_account.py:_subscription_from_payload
 * fx = {value:any} -> sorted json of the coerced subscription, or "null" */
char *nf67_subscription_json(const json_t *fx) {
    const json_t *v = json_obj_get(fx, "value");
    if (!v || v->type != JSON_OBJECT) return strdup("null");
    char *out = (char *)malloc(4096);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    int first = 1;
    out[pos++] = '{';
    /* sorted: credits_remaining, current_period_end, monthly_charge, monthly_credits, plan, rollover_credits, tier */
    {
        double d = 0;
        int ok = nf67_coerce_float(json_obj_get(v, "credits_remaining"), &d);
        char kb[160];
        size_t p = pos;
        snprintf(kb, sizeof kb, "\"credits_remaining\": ");
        size_t l = strlen(kb);
        if (p + l < 4096) { memcpy(out + p, kb, l); p += l; }
        if (ok) { char nb[64]; nf67_fmt_float(nb, sizeof nb, d); size_t nl = strlen(nb); memcpy(out + p, nb, nl + 1); p += nl; }
        else { memcpy(out + p, "null", 5); p += 4; }
        pos = p;
        first = 0;
    }
    nf67_field_str(out, 4096, &pos, "current_period_end", json_obj_get(v, "current_period_end"), first);
    {
        static const char *const fkeys[] = {"monthly_charge", "monthly_credits", NULL};
        for (int i = 0; fkeys[i]; i++) {
            double d = 0;
            int ok = nf67_coerce_float(json_obj_get(v, fkeys[i]), &d);
            char kb[160];
            size_t p = pos;
            if (p + 2 < 4096) { out[p++] = ','; out[p++] = ' '; }
            snprintf(kb, sizeof kb, "\"%s\": ", fkeys[i]);
            size_t l = strlen(kb);
            if (p + l < 4096) { memcpy(out + p, kb, l); p += l; }
            if (ok) { char nb[64]; nf67_fmt_float(nb, sizeof nb, d); size_t nl = strlen(nb); memcpy(out + p, nb, nl + 1); p += nl; }
            else { memcpy(out + p, "null", 5); p += 4; }
            out[p] = 0;
            pos = p;
        }
    }
    nf67_field_str(out, 4096, &pos, "plan", json_obj_get(v, "plan"), 0);
    {
        double d = 0;
        int ok = nf67_coerce_float(json_obj_get(v, "rollover_credits"), &d);
        char kb[160];
        size_t p = pos;
        if (p + 2 < 4096) { out[p++] = ','; out[p++] = ' '; }
        snprintf(kb, sizeof kb, "\"rollover_credits\": ");
        size_t l = strlen(kb);
        if (p + l < 4096) { memcpy(out + p, kb, l); p += l; }
        if (ok) { char nb[64]; nf67_fmt_float(nb, sizeof nb, d); size_t nl = strlen(nb); memcpy(out + p, nb, nl + 1); p += nl; }
        else { memcpy(out + p, "null", 5); p += 4; }
        out[p] = 0;
        pos = p;
    }
    {
        long long iv = 0;
        int ok = nf67_coerce_int(json_obj_get(v, "tier"), &iv);
        char tmp[192];
        size_t p = pos;
        if (p + 2 < 4096) { out[p++] = ','; out[p++] = ' '; }
        if (ok) snprintf(tmp, sizeof tmp, "\"tier\": %lld", iv);
        else snprintf(tmp, sizeof tmp, "\"tier\": null");
        size_t l = strlen(tmp);
        if (p + l < 4096) { memcpy(out + p, tmp, l); p += l; }
        out[p] = 0;
        pos = p;
    }
    if (pos + 1 < 4096) out[pos++] = '}';
    out[pos] = 0;
    return out;
}

/* python str(error) for the _error_info error fixture */
static void nf67_str_error(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else nf67_fmt_float(out, cap, d);
        return;
    }
    snprintf(out, cap, "None");
}

/* PoP: nf67_error_info_json @ slermes_cli/nous_account.py:_error_info
 * fx = {error:any, logged_in:bool, failure:str, portal_base_url:str|null,
 *       account_tier:str|null, raw_account:any}
 * Renders the snapshot fields as sorted json. */
char *nf67_error_info_json(const json_t *fx) {
    char *out = (char *)malloc(8192);
    if (!out) return strdup("null");
    size_t pos = 0;
    out[0] = 0;
    out[pos++] = '{';
    int first = 1;
    /* account_tier */
    nf67_field_str(out, 8192, &pos, "account_tier", json_obj_get(fx, "account_tier"), first);
    first = 0;
    {
        char errb[1024];
        nf67_str_error(errb, sizeof errb, json_obj_get(fx, "error"));
        /* error: <str> quoted manually */
        size_t p = pos;
        if (p + 2 < 8192) { out[p++] = ','; out[p++] = ' '; }
        const char *kb = "\"error\": ";
        size_t l = strlen(kb);
        memcpy(out + p, kb, l); p += l;
        nf67_escape(out, 8192, &p, errb);
        pos = p;
    }
    {
        /* failure: BillingLookupFailure member NAME (fixture) -> enum value */
        const char *fname = nf64_str(fx, "failure");
        const char *fval = fname;
        if (fname && strcmp(fname, "AUTH_REJECTED") == 0) fval = "auth_rejected";
        else if (fname && strcmp(fname, "RETRYABLE") == 0) fval = "retryable";
        json_t *tmp = json_object();
        if (fval) json_set(tmp, "failure", json_string(fval));
        nf67_field_str(out, 8192, &pos, "failure", json_obj_get(tmp, "failure"), 0);
        json_free(tmp);
    }
    {
        size_t p = pos;
        const char *kb = ", \"fresh\": false";
        size_t l = strlen(kb);
        if (p + l < 8192) { memcpy(out + p, kb, l); p += l; }
        out[p] = 0;
        pos = p;
    }
    {
        const json_t *lv = json_obj_get(fx, "logged_in");
        const char *kb1 = ", \"logged_in\": ";
        const char *val = (lv && lv->type == JSON_BOOL && lv->bool_val) ? "true" : "false";
        size_t p = pos;
        size_t l = strlen(kb1);
        if (p + l < 8192) { memcpy(out + p, kb1, l); p += l; }
        l = strlen(val);
        if (p + l < 8192) { memcpy(out + p, val, l); p += l; }
        out[p] = 0;
        pos = p;
    }
    nf67_field_str(out, 8192, &pos, "portal_base_url", json_obj_get(fx, "portal_base_url"), 0);
    {
        size_t p = pos;
        const char *kb = ", \"source\": \"error\"";
        size_t l = strlen(kb);
        if (p + l < 8192) { memcpy(out + p, kb, l); p += l; }
        out[p] = 0;
        pos = p;
    }
    (void)first;
    if (pos + 1 < 8192) out[pos++] = '}';
    out[pos] = 0;
    return out;
}

/* PoP: nf67_no_paid_json @ slermes_cli/nous_account.py:_no_paid_access_message
 * fx = {account:{...}, capability, billing_url, in_chat} — shares the nf64 body. */
char *nf67_no_paid_json(const json_t *fx) {
    const json_t *acct = json_obj_get(fx, "account");
    const char *capability = nf64_str(fx, "capability");
    if (!capability) capability = "this feature";
    const char *billing = nf64_str(fx, "billing_url");
    if (!billing) billing = "";
    int in_chat = nf64_bool(fx, "in_chat");
    return nf64_no_paid_message(acct && acct->type == JSON_OBJECT ? acct : json_object(),
                                capability, billing, in_chat);
}
