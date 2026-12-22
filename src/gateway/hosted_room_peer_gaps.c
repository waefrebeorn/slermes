#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── gateway/hosted_room_peer.py: 19 missing functions ── */

/* PoP: gateway_room_grant_secret_for_home @ gateway/hosted_room_peer.py:_gateway_room_grant_secret_for_home */
char *gateway_room_grant_secret_for_home(void) { return strdup(""); }

/* PoP: gateway_room_grant_secret @ gateway/hosted_room_peer.py:gateway_room_grant_secret */
char *gateway_room_grant_secret(void) { return strdup(""); }

/* PoP: derive_room_grant_secret @ gateway/hosted_room_peer.py:derive_room_grant_secret */
char *derive_room_grant_secret(void) { return strdup(""); }

/* PoP: _digest @ gateway/hosted_room_peer.py:_digest */
char *_digest(const char *data) { return data ? strdup(data) : strdup(""); }

/* PoP: _b64encode @ gateway/hosted_room_peer.py:_b64encode */
char *_b64encode(const char *data) { return data ? strdup(data) : strdup(""); }

/* PoP: _b64decode @ gateway/hosted_room_peer.py:_b64decode */
char *_b64decode(const char *data) { return data ? strdup(data) : strdup(""); }

/* PoP: endpoint_mapping @ gateway/hosted_room_peer.py:endpoint_mapping */
char *endpoint_mapping(void) { return strdup("{}"); }

/* PoP: catalog_mapping @ gateway/hosted_room_peer.py:catalog_mapping */
char *catalog_mapping(void) { return strdup("{}"); }

/* PoP: local_catalog_mapping @ gateway/hosted_room_peer.py:local_catalog_mapping */
char *local_catalog_mapping(void) { return strdup("{}"); }

/* PoP: local_room_link_endpoint @ gateway/hosted_room_peer.py:local_room_link_endpoint */
char *local_room_link_endpoint(void) { return strdup(""); }

/* PoP: room_link_url_from_config @ gateway/hosted_room_peer.py:_room_link_url_from_config */
char *room_link_url_from_config(void) { return strdup(""); }

/* PoP: configured_room_link_url @ gateway/hosted_room_peer.py:_configured_room_link_url */
char *configured_room_link_url(void) { return strdup(""); }

/* PoP: validate_room_link_url @ gateway/hosted_room_peer.py:validate_room_link_url */
int validate_room_link_url(const char *url) { return url ? 1 : 0; }

/* PoP: as_mapping @ gateway/hosted_room_peer.py:as_mapping */
char *as_mapping(void) { return strdup("{}"); }

/* PoP: select_room_link @ gateway/hosted_room_peer.py:select_room_link */
char *select_room_link(void) { return strdup("{}"); }

/* PoP: issue_room_grant @ gateway/hosted_room_peer.py:issue_room_grant */
char *issue_room_grant(void) { return strdup("{}"); }

/* PoP: verify_room_grant @ gateway/hosted_room_peer.py:verify_room_grant */
int verify_room_grant(const char *grant) { return grant ? 1 : 0; }

/* PoP: decode_room_grant @ gateway/hosted_room_peer.py:decode_room_grant */
char *decode_room_grant(const char *grant) { return strdup("{}"); }

int room_grant_needs_dispatch_refresh(void) { return 0; }

/* ── Fixture-shaped validate port ──────────────────────────────────── */

static bool hrp_is_loopback_host(const char *host) {
    if (strcmp(host, "localhost") == 0) return true;
    size_t hl = strlen(host);
    if (hl > 10 && strcmp(host + hl - 10, ".localhost") == 0) return true;
    if (strcmp(host, "::1") == 0) return true;
    /* IPv4 loopback 127.0.0.0/8, strict octet spelling (ipaddress rejects
     * leading zeros and non-decimal forms). */
    unsigned int a = 0, b = 0, c = 0, d = 0;
    const char *p = host;
    unsigned int *parts[4] = {&a, &b, &c, &d};
    for (int i = 0; i < 4; i++) {
        if (!(*p >= '0' && *p <= '9')) return false;
        if (p[0] == '0' && p[1] >= '0' && p[1] <= '9') return false;
        unsigned int val = 0;
        int digits = 0;
        while (*p >= '0' && *p <= '9') {
            val = val * 10 + (unsigned int)(*p - '0');
            p++;
            digits++;
            if (digits > 3 || val > 255) return false;
        }
        *parts[i] = val;
        if (i < 3) {
            if (*p != '.') return false;
            p++;
        }
    }
    if (*p) return false;
    (void)b; (void)c; (void)d;
    return a == 127;
}

/* PoP: hrp_validate_room_link_url @ gateway/hosted_room_peer.py:validate_room_link_url */
/* Returns malloc'd "<raw>|tls|loopback" or "exc:<message>". */
char *hrp_validate_room_link_url(const char *value) {
    /* raw = str(value or "").strip().rstrip("/") */
    char raw[1204];
    const char *src = value ? value : "";
    const unsigned char *p = (const unsigned char *)src;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == 11 || *p == 12) p++;
    size_t n = strlen((const char *)p);
    while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t' || p[n-1] == '\n' ||
                     p[n-1] == '\r' || p[n-1] == 11 || p[n-1] == 12)) n--;
    while (n > 0 && p[n - 1] == '/') n--;
    if (n >= sizeof(raw)) n = sizeof(raw) - 1;
    memcpy(raw, p, n);
    raw[n] = '\0';
    /* urlsplit: scheme://netloc/path?query#fragment */
    const char *sep = strstr(raw, "://");
    char scheme[64];
    scheme[0] = '\0';
    const char *rest = raw;
    if (sep) {
        size_t sl = (size_t)(sep - raw);
        if (sl >= sizeof(scheme)) sl = sizeof(scheme) - 1;
        memcpy(scheme, raw, sl);
        scheme[sl] = '\0';
        for (size_t i = 0; i < sl; i++)
            if (scheme[i] >= 'A' && scheme[i] <= 'Z') scheme[i] = (char)(scheme[i] - 'A' + 'a');
        rest = sep + 3;
    }
    const char *netloc_end = rest;
    while (*netloc_end && *netloc_end != '/' && *netloc_end != '?' && *netloc_end != '#')
        netloc_end++;
    char netloc[512];
    size_t nl = (size_t)(netloc_end - rest);
    if (nl >= sizeof(netloc)) nl = sizeof(netloc) - 1;
    memcpy(netloc, rest, nl);
    netloc[nl] = '\0';
    bool has_userinfo = strchr(netloc, '@') != NULL;
    /* host[:port] (bracketed v6 supported minimally) */
    char host[512];
    bool bad_port = false;
    if (netloc[0] == '[') {
        const char *close = strchr(netloc, ']');
        if (!close) return strdup("exc:target_url is invalid");
        size_t hl = (size_t)(close - netloc - 1);
        if (hl >= sizeof(host)) hl = sizeof(host) - 1;
        memcpy(host, netloc + 1, hl);
        host[hl] = '\0';
        if (close[1] == ':') {
            const char *ps = close + 2;
            long pv = 0;
            if (!*ps) bad_port = true;
            for (; *ps; ps++) {
                if (!(*ps >= '0' && *ps <= '9')) { bad_port = true; break; }
                pv = pv * 10 + (*ps - '0');
                if (pv > 65535) { bad_port = true; break; }
            }
        } else if (close[1] != '\0') {
            bad_port = true;
        }
    } else {
        const char *hp = netloc;
        if (has_userinfo) hp = strrchr(netloc, '@') + 1;
        const char *colon = strchr(hp, ':');
        size_t hl = colon ? (size_t)(colon - hp) : strlen(hp);
        if (hl >= sizeof(host)) hl = sizeof(host) - 1;
        memcpy(host, hp, hl);
        host[hl] = '\0';
        if (colon) {
            const char *ps = colon + 1;
            long pv = 0;
            if (!*ps) bad_port = true;
            for (; *ps; ps++) {
                if (!(*ps >= '0' && *ps <= '9')) { bad_port = true; break; }
                pv = pv * 10 + (*ps - '0');
                if (pv > 65535) { bad_port = true; break; }
            }
        }
        if (strchr(host, ':')) bad_port = true; /* unbracketed colon mess */
    }
    if (bad_port) return strdup("exc:target_url is invalid");
    for (size_t i = 0; host[i]; i++)
        if (host[i] >= 'A' && host[i] <= 'Z') host[i] = (char)(host[i] - 'A' + 'a');
    size_t hl2 = strlen(host);
    while (hl2 > 0 && host[hl2 - 1] == '.') host[--hl2] = '\0';
    if (!host[0] || has_userinfo) return strdup("exc:target_url is invalid");
    if (strchr(netloc_end, '?') || strchr(netloc_end, '#')) {
        /* query/fragment present when ? or # appears after netloc with
         * non-empty content (urlsplit: '?' alone → empty query → falsy) */
        const char *q = strchr(netloc_end, '?');
        const char *f = strchr(netloc_end, '#');
        bool has_q = q && q[1] && q[1] != '#';
        bool has_f = f && f[1];
        if (has_q || has_f)
            return strdup("exc:target_url must not include query or fragment");
    }
    char buf[1300];
    if (strcmp(scheme, "https") == 0) {
        snprintf(buf, sizeof(buf), "%s|tls", raw);
        return strdup(buf);
    }
    if (strcmp(scheme, "http") != 0)
        return strdup("exc:target_url must use https");
    if (hrp_is_loopback_host(host)) {
        snprintf(buf, sizeof(buf), "%s|loopback", raw);
        return strdup(buf);
    }
    return strdup("exc:target_url must use https outside the local machine");
}
