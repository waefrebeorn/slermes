#include "slermes_json.h"
#include <stdio.h>
/*
 * port_nous_billing_remaining.c — Port of slermes_cli/nous_billing.py
 * billing API surface. Portal URL resolution, retry-after parsing,
 * billing state/charge/auto-top-up endpoints.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include "slermes_http.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: nb2_error_init @ slermes_cli/nous_billing.py:__init__ */
char *nb2_error_init(const char *message, const char *status, const char *error) {
    char *out = NULL;
    asprintf(&out, "{\"message\": \"%s\", \"status\": \"%s\", \"error\": \"%s\"}",
             message ? message : "", status ? status : "", error ? error : "");
    return out;
}

/* PoP: nb2_resolve_portal_base_url @ slermes_cli/nous_billing.py:resolve_portal_base_url */
char *nb2_resolve_portal_base_url(void) {
    /* Python: login-time precedence env. */
    const char *v = getenv("SLERMES_PORTAL_BASE_URL");
    if (v && *v) return strdup(v);
    return strdup("https://portal.nousresearch.com");
}

/* PoP: nb2_absolutize_portal_url @ slermes_cli/nous_billing.py:_absolutize_portal_url */
char *nb2_absolutize_portal_url(const char *portal_url) {
    /* Python: relative server url → absolute. */
    if (!portal_url) return NULL;
    if (strncmp(portal_url, "http://", 7) == 0 || strncmp(portal_url, "https://", 8) == 0)
        return strdup(portal_url);
    char *base = nb2_resolve_portal_base_url();
    char *out = NULL;
    asprintf(&out, "%s%s", base, portal_url[0] == '/' ? portal_url : "/");
    free(base);
    return out;
}

/* PoP: nb2_retry_after_seconds @ slermes_cli/nous_billing.py:_retry_after_seconds */
long nb2_retry_after_seconds(const char *header_value) {
    /* Python: integer seconds or None. */
    if (!header_value || !*header_value) return -1;
    char *end = NULL;
    long v = strtol(header_value, &end, 10);
    if (end == header_value || *end != '\0') return -1;
    return v;
}

/* PoP: nb2_get_billing_state @ slermes_cli/nous_billing.py:get_billing_state */
char *nb2_get_billing_state(const char *base_url, const char *token) {
    /* Python: GET /api/billing/state — REAL http. */
    if (!base_url) return NULL;
    char *url = NULL;
    asprintf(&url, "%s/api/billing/state", base_url);
    http_t *h = http_new(20);
    if (!h) { free(url); return NULL; }
    char *hdr = NULL;
    if (token && *token) asprintf(&hdr, "Authorization: Bearer %s", token);
    http_resp_t *r = http_get(h, url, hdr);
    char *out = NULL;
    if (r && r->body) out = strdup(r->body);
    if (r) http_resp_free(r);
    http_free(h);
    free(hdr);
    free(url);
    return out;
}

/* PoP: nb2_patch_auto_top_up @ slermes_cli/nous_billing.py:patch_auto_top_up */
char *nb2_patch_auto_top_up(const char *base_url, const char *token, const char *config_json) {
    /* Python: PATCH /api/billing/auto-top-up. */
    if (!base_url) return NULL;
    char *url = NULL;
    asprintf(&url, "%s/api/billing/auto-top-up", base_url);
    http_t *h = http_new(20);
    if (!h) { free(url); return NULL; }
    char *hdr = NULL;
    if (token && *token) asprintf(&hdr, "Authorization: Bearer %s", token);
    http_resp_t *r = http_request(h, HTTP_PUT, url, hdr, config_json ? config_json : "{}",
                                  config_json ? strlen(config_json) : 2);
    char *out = NULL;
    if (r && r->body) out = strdup(r->body);
    if (r) http_resp_free(r);
    http_free(h);
    free(hdr);
    free(url);
    return out;
}

/* PoP: nb2_post_charge @ slermes_cli/nous_billing.py:post_charge */
char *nb2_post_charge(const char *base_url, const char *token, const char *payload_json, const char *idempotency_key) {
    /* Python: POST /api/billing/charge with Idempotency-Key. */
    if (!base_url) return NULL;
    char *url = NULL;
    asprintf(&url, "%s/api/billing/charge", base_url);
    http_t *h = http_new(30);
    if (!h) { free(url); return NULL; }
    char *hdr = NULL;
    if (token && *token)
        asprintf(&hdr, "Authorization: Bearer %s\nIdempotency-Key: %s",
                 token, idempotency_key ? idempotency_key : "");
    http_resp_t *r = http_request(h, HTTP_POST, url, hdr, payload_json ? payload_json : "{}",
                                  payload_json ? strlen(payload_json) : 2);
    char *out = NULL;
    if (r && r->body) out = strdup(r->body);
    if (r) http_resp_free(r);
    http_free(h);
    free(hdr);
    free(url);
    return out;
}

/* PoP: nb2_get_charge_status @ slermes_cli/nous_billing.py:get_charge_status */
char *nb2_get_charge_status(const char *base_url, const char *token, const char *charge_id) {
    /* Python: GET /api/billing/charge/{id}. */
    if (!base_url || !charge_id) return NULL;
    char *url = NULL;
    asprintf(&url, "%s/api/billing/charge/%s", base_url, charge_id);
    http_t *h = http_new(20);
    if (!h) { free(url); return NULL; }
    char *hdr = NULL;
    if (token && *token) asprintf(&hdr, "Authorization: Bearer %s", token);
    http_resp_t *r = http_get(h, url, hdr);
    char *out = NULL;
    if (r && r->body) out = strdup(r->body);
    if (r) http_resp_free(r);
    http_free(h);
    free(hdr);
    free(url);
    return out;
}

/* ── Fixture-shaped nous-billing ports (batch 34) ──────────────────── */

/* PoP: nb34_absolutize_portal_url_json @ slermes_cli/nous_billing.py:_absolutize_portal_url */
/* fx = {"portal_url": str|null, "base": str} — urljoin(base.rstrip('/') + '/', portal_url) */
char *nb34_absolutize_portal_url_json(const json_t *fx) {
    const json_t *pv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "portal_url") : NULL;
    const char *portal = (pv && pv->type == JSON_STRING && pv->str_val) ? pv->str_val : NULL;
    bool blank = !portal;
    if (portal) {
        const char *q = portal;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        blank = !*q;
    }
    if (blank) {
        if (pv && pv->type == JSON_STRING && pv->str_val) return strdup(pv->str_val);
        return strdup("null");
    }
    /* urlsplit strips leading C0 controls/space before joining */
    while (*portal == ' ' || *portal == '\t' || *portal == '\n' || *portal == '\r') portal++;
    const json_t *bv = fx ? json_obj_get(fx, "base") : NULL;
    const char *base0 = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    char base[1200];
    snprintf(base, sizeof(base), "%s", base0);
    size_t bl = strlen(base);
    while (bl > 0 && base[bl-1] == '/') base[--bl] = '\0';
    /* urljoin(base + '/', portal) */
    char *out = NULL;
    /* scheme detection: ALPHA *( alnum / "+" / "-" / "." ) ":" */
    bool absolute = false;
    if (portal[0]) {
        const char *c = portal;
        if ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z')) {
            c++;
            while ((*c >= 'A' && *c <= 'Z') || (*c >= 'a' && *c <= 'z') ||
                   (*c >= '0' && *c <= '9') || *c == '+' || *c == '-' || *c == '.') c++;
            if (*c == ':') absolute = true;
        }
    }
    if (absolute) return strdup(portal);
    if (portal[0] == '/' && portal[1] == '/') {
        /* scheme-relative: inherit base scheme */
        const char *scheme_end = strstr(base, "://");
        if (scheme_end) {
            asprintf(&out, "%.*s:%s", (int)(scheme_end - base), base, portal);
            return out;
        }
        return strdup(portal);
    }
    if (portal[0] == '/') {
        /* absolute path: scheme://authority of base + portal */
        const char *hp = strstr(base, "://");
        if (hp) {
            const char *auth = hp + 3;
            const char *slash = strchr(auth, '/');
            if (slash) asprintf(&out, "%.*s%s", (int)(slash - base), base, portal);
            else asprintf(&out, "%s%s", base, portal);
            return out;
        }
        asprintf(&out, "%s%s", base, portal);
        return out;
    }
    asprintf(&out, "%s/%s", base, portal);
    return out;
}

/* PoP: nb34_retry_after_seconds_json @ slermes_cli/nous_billing.py:_retry_after_seconds */
/* fx = {"seconds": float|null} — int(seconds) truncation */
char *nb34_retry_after_seconds_json(const json_t *fx) {
    const json_t *sv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "seconds") : NULL;
    if (!sv || sv->type != JSON_NUMBER) return strdup("null");
    char out[64];
    snprintf(out, sizeof(out), "%lld", (long long)sv->num_val);
    return strdup(out);
}
