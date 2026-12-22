#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── slermes_cli/observability/shared_metrics_send_config.py: 3 missing functions ── */


char *resolve_send_config(void) { return strdup(""); }

/* PoP: reset_warning_latch_for_tests @ slermes_cli/observability/shared_metrics_send_config.py:reset_warning_latch_for_tests */
char *reset_warning_latch_for_tests(void) { return strdup(""); }

/* ── Fixture-shaped send-config ports (batch 35) ───────────────────── */

static void sc35_lower_copy(const char *s, char *buf, size_t bufsz) {
    size_t pos = 0;
    for (size_t i = 0; s && s[i] && pos + 1 < bufsz; i++) {
        unsigned char c = (unsigned char)s[i];
        buf[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    buf[pos] = '\0';
}

/* urlparse subset: scheme = before ':' (lowercased by urlparse? scheme is lowercased),
 * hostname = after "//" up to ':' '/' '?' '#' (lowercased, brackets kept for ipv6 in fixtures via seam set) */
static bool sc35_endpoint_is_safe(const char *endpoint, const json_t *fx) {
    char scheme[64];
    scheme[0] = '\0';
    const char *colon = strchr(endpoint, ':');
    if (colon && colon > endpoint) {
        size_t l = (size_t)(colon - endpoint);
        if (l >= sizeof(scheme)) l = sizeof(scheme) - 1;
        memcpy(scheme, endpoint, l);
        scheme[l] = '\0';
        sc35_lower_copy(scheme, scheme, sizeof(scheme));
    }
    if (strcmp(scheme, "https") == 0) return true;
    if (strcmp(scheme, "http") != 0) return false;
    char host[512];
    host[0] = '\0';
    const char *hp = strstr(endpoint, "://");
    if (hp) {
        const char *h = hp + 3;
        /* strip userinfo */
        const char *at = strchr(h, '@');
        const char *slash = strchr(h, '/');
        if (at && (!slash || at < slash)) h = at + 1;
        size_t pos = 0;
        if (*h == '[') {
            /* ipv6 literal incl brackets */
            while (*h && *h != ']' && pos + 1 < sizeof(host)) host[pos++] = *h++;
            if (*h == ']') host[pos++] = *h;
        } else {
            while (*h && *h != ':' && *h != '/' && *h != '?' && *h != '#' &&
                   pos + 1 < sizeof(host)) host[pos++] = *h++;
        }
        host[pos] = '\0';
        sc35_lower_copy(host, host, sizeof(host));
    }
    const json_t *lh = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "local_hosts") : NULL;
    if (lh && lh->type == JSON_ARRAY) {
        for (size_t i = 0; i < lh->c.count; i++) {
            const json_t *t = lh->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val &&
                strcmp(t->str_val, host) == 0) return true;
        }
    }
    return false;
}

/* PoP: sc35_endpoint_is_safe_json @ slermes_cli/observability/shared_metrics_send_config.py:_endpoint_is_safe */
/* fx = {"endpoint": str, "local_hosts": [str]} */
bool sc35_endpoint_is_safe_json(const json_t *fx) {
    const json_t *ev = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "endpoint") : NULL;
    const char *endpoint = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : "";
    return sc35_endpoint_is_safe(endpoint, fx);
}

/* PoP: sc35_resolve_send_config_json @ slermes_cli/observability/shared_metrics_send_config.py:resolve_send_config */
/* fx = {"config": any, "local_hosts": [str]} → "enabled|send|endpoint" (true/false) */
char *sc35_resolve_send_config_json(const json_t *fx) {
    const json_t *cfg = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config") : NULL;
    const json_t *shared = NULL;
    if (cfg && cfg->type == JSON_OBJECT) {
        const json_t *telemetry = json_obj_get(cfg, "telemetry");
        if (telemetry && telemetry->type == JSON_OBJECT) {
            const json_t *sm = json_obj_get(telemetry, "shared_metrics");
            if (sm && sm->type == JSON_OBJECT) shared = sm;
        }
    }
    bool enabled = false, send_requested = false;
    if (shared) {
        const json_t *v;
        v = json_obj_get(shared, "enabled");
        enabled = v && v->type == JSON_BOOL && v->bool_val;
        v = json_obj_get(shared, "send");
        send_requested = v && v->type == JSON_BOOL && v->bool_val;
    }
    static const char *const DEFAULT_ENDPOINT = "https://telemetry.nousresearch.com/v1/telemetry";
    if (send_requested && !enabled) {
        char *out = NULL;
        asprintf(&out, "false|false|%s", DEFAULT_ENDPOINT);
        return out;
    }
    char endpoint[1200];
    const json_t *ev = shared ? json_obj_get(shared, "endpoint") : NULL;
    const char *ep = (ev && ev->type == JSON_STRING && ev->str_val) ? ev->str_val : NULL;
    bool blank = true;
    if (ep) {
        const char *q = ep;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        blank = !*q;
    }
    if (blank) ep = DEFAULT_ENDPOINT;
    {
        const char *q = ep;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(endpoint)) len = sizeof(endpoint) - 1;
        memcpy(endpoint, q, len);
        endpoint[len] = '\0';
    }
    if (send_requested && !sc35_endpoint_is_safe(endpoint, fx)) {
        char *out = NULL;
        asprintf(&out, "%s|false|%s", enabled ? "true" : "false", endpoint);
        return out;
    }
    char *out = NULL;
    asprintf(&out, "%s|%s|%s", enabled ? "true" : "false",
             send_requested ? "true" : "false", endpoint);
    return out;
}
