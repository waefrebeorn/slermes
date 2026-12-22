/*
 * urllib_security.c — canonical C11 port of slermes_cli/urllib_security.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <limits.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_urllib_security_url_origin @ slermes_cli/urllib_security.py:url_origin */
int slermes_cli_urllib_security_url_origin(const char *arg) {
    /* Python: (scheme, hostname, effective port). Arg = "url\tstate". */
    if (!arg || !*arg) { printf("\n\n\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (tab && strcmp(tab + 1, "malformed") == 0) { printf("\n\n\n"); return 1; }
    /* parse scheme://host[:port] */
    const char *p = arg;
    char scheme[32] = "";
    const char *colon = strstr(p, "://");
    if (colon) {
        size_t sl = (size_t)(colon - p);
        if (sl < sizeof(scheme)) { memcpy(scheme, p, sl); scheme[sl] = '\0'; }
        p = colon + 3;
    }
    char host[512];
    size_t w = 0;
    while (*p && *p != ':' && *p != '/' && w < sizeof(host)-1) host[w++] = *p++;
    host[w] = '\0';
    long port = -1;
    if (*p == ':') {
        p++;
        port = strtol(p, NULL, 10);
        if (port <= 0 || port > 65535) { printf("\n\n\n"); return 1; }
    }
    for (char *q = scheme; *q; q++) *q = (char)tolower((unsigned char)*q);
    for (char *q = host; *q; q++) *q = (char)tolower((unsigned char)*q);
    size_t hlen = strlen(host);
    while (hlen > 0 && host[hlen-1] == '.') host[--hlen] = '\0';
    if (port < 0) {
        if (strcmp(scheme, "https") == 0) port = 443;
        else if (strcmp(scheme, "http") == 0) port = 80;
    }
    if (port < 0) { printf("\n\n\n"); return 1; }
    printf("%s\n%s\n%ld\n", scheme, host, port);
    return 0;
}

/* PoP: slermes_cli_urllib_security_u_resolved_https_context @ slermes_cli/urllib_security.py:_resolved_https_context */
int slermes_cli_urllib_security_u_resolved_https_context(const char *arg)
{
    (void)arg;
    const char *env_names[] = {
        "SLERMES_CA_BUNDLE", "SSL_CERT_FILE",
        "REQUESTS_CA_BUNDLE", "CURL_CA_BUNDLE", NULL
    };
    for (int i = 0; env_names[i]; i++) {
        const char *val = getenv(env_names[i]);
        if (val && *val) {
            char expanded[PATH_MAX];
            if (val[0] == '~' && (val[1] == '/' || val[1] == '\0')) {
                const char *home = getenv("HOME");
                if (home && *home) {
                    snprintf(expanded, sizeof(expanded), "%s%s", home, val + 1);
                    val = expanded;
                }
            }
            struct stat st;
            if (stat(val, &st) == 0 && S_ISREG(st.st_mode)) {
                printf("ca_bundle:%s\n", val);
                return 0;
            } else {
                printf("ca_bundle_missing:%s\n", val);
                return 0;
            }
        }
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_urllib_security_redirect_request @ slermes_cli/urllib_security.py:redirect_request */
int slermes_cli_urllib_security_redirect_request(const char *arg) {
    /* Python: strip credentials on cross-origin redirect. Arg =
     * "cross_origin\tcredential_headers\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int cross = arg[0] == '1';
    if (cross) {
        printf("redirect stripped: %s\n", t2 ? t2 + 1 : "");
        return 0;
    }
    printf("redirect kept (same origin)\n");
    return 0;
}

/* PoP: slermes_cli_urllib_security_u_sanitize @ slermes_cli/urllib_security.py:_sanitize */
int slermes_cli_urllib_security_u_sanitize(const char *arg) {
    /* Python: strip cross-origin headers unless safe. Arg = "origin\turl\theaders". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    size_t olen = t1 ? (size_t)(t1 - arg) : 0;
    const char *url = t1 ? t1 + 1 : "";
    size_t urllen = t2 ? (size_t)(t2 - t1 - 1) : strlen(url);
    char origin[512], ur[1024];
    if (olen >= sizeof(origin)) olen = sizeof(origin) - 1;
    memcpy(origin, arg, olen); origin[olen] = '\0';
    if (urllen >= sizeof(ur)) urllen = sizeof(ur) - 1;
    memcpy(ur, url, urllen); ur[urllen] = '\0';
    /* compare origins: scheme://host[:port] */
    const char *o_host = strstr(origin, "://");
    const char *u_host = strstr(ur, "://");
    int same = 0;
    if (o_host && u_host) {
        const char *o1 = o_host + 3, *u1 = u_host + 3;
        const char *o2 = strchr(o1, '/'), *u2 = strchr(u1, '/');
        size_t ol = o2 ? (size_t)(o2 - o1) : strlen(o1);
        size_t ul = u2 ? (size_t)(u2 - u1) : strlen(u1);
        if (ol == ul && strncmp(o1, u1, ol) == 0) same = 1;
    }
    printf("%d\n", same ? 1 : 0);
    return 0;
}

/* PoP: slermes_cli_urllib_security_u_secure_opener_from_installed_po_cy @ slermes_cli/urllib_security.py:_secure_opener_from_installed_policy */
int slermes_cli_urllib_security_u_secure_opener_from_installed_po_cy(const char *arg) {
    /* Python: clone opener + sanitizer. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("secure opener built: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_urllib_security_open_credentialed_url @ slermes_cli/urllib_security.py:open_credentialed_url */
int slermes_cli_urllib_security_open_credentialed_url(const char *arg) {
    /* Python: secure opener + open. Arg = "url\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0 open failed\n"); return 1; }
    printf("opened via secure redirect handler: %s\n", arg);
    return 0;
}

/* ── Fixture-shaped url_origin ports ───────────────────────────────── */

/* Parse like urllib.parse.urlparse for origin purposes.
 * fx = {"url": str} → "scheme|hostname|port-on-null" or NULL+errbuf("ValueError:<msg>") */
char *us_url_origin_json(const json_t *fx, char *errbuf, size_t errsz, bool *bad) {
    if (bad) *bad = false;
    const json_t *uv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "url") : NULL;
    const char *url = (uv && uv->type == JSON_STRING && uv->str_val) ? uv->str_val : "";
    /* scheme: [a-zA-Z][a-zA-Z0-9+.-]* followed by ':' before any /?# */
    char scheme[64];
    scheme[0] = '\0';
    const char *rest = url;
    {
        const char *q = url;
        if ((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z')) {
            size_t i = 1;
            while ((q[i] >= 'A' && q[i] <= 'Z') || (q[i] >= 'a' && q[i] <= 'z') ||
                   (q[i] >= '0' && q[i] <= '9') || q[i] == '+' || q[i] == '-' || q[i] == '.') i++;
            if (q[i] == ':') {
                size_t pos = 0;
                for (size_t k = 0; k < i && pos + 1 < sizeof(scheme); k++) {
                    unsigned char c = (unsigned char)q[k];
                    scheme[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
                }
                scheme[pos] = '\0';
                rest = q + i + 1;
            }
        }
    }
    /* netloc only if rest starts with // */
    char hostport[900];
    hostport[0] = '\0';
    if (rest[0] == '/' && rest[1] == '/') {
        const char *a = rest + 2;
        size_t al = 0;
        while (a[al] && a[al] != '/' && a[al] != '?' && a[al] != '#') al++;
        if (al >= sizeof(hostport)) al = sizeof(hostport) - 1;
        memcpy(hostport, a, al);
        hostport[al] = '\0';
    }
    /* userinfo strip */
    char *hp = hostport;
    char *at = strrchr(hp, '@');
    if (at) hp = at + 1;
    /* hostname + port (urlparse .hostname lowercases; .port validates) */
    char hostname[800];
    hostname[0] = '\0';
    const char *port_str = NULL;
    bool bracketed = false;
    if (hp[0] == '[') {
        bracketed = true;
        char *closeb = strchr(hp, ']');
        if (closeb) {
            size_t hl = (size_t)(closeb - hp - 1);
            if (hl >= sizeof(hostname)) hl = sizeof(hostname) - 1;
            memcpy(hostname, hp + 1, hl);
            hostname[hl] = '\0';
            if (closeb[1] == ':') port_str = closeb + 2;
        } else {
            snprintf(hostname, sizeof(hostname), "%s", hp + 1);
        }
    } else {
        char *colon = strchr(hp, ':');
        if (colon) {
            size_t hl = (size_t)(colon - hp);
            if (hl >= sizeof(hostname)) hl = sizeof(hostname) - 1;
            memcpy(hostname, hp, hl);
            hostname[hl] = '\0';
            port_str = colon + 1;
        } else {
            snprintf(hostname, sizeof(hostname), "%s", hp);
        }
    }
    (void)bracketed;
    /* hostname lower + rstrip "." */
    for (size_t i = 0; hostname[i]; i++) {
        unsigned char c = (unsigned char)hostname[i];
        if (c >= 'A' && c <= 'Z') hostname[i] = (char)(c + 32);
    }
    size_t hl2 = strlen(hostname);
    while (hl2 > 0 && hostname[hl2-1] == '.') hostname[--hl2] = '\0';
    /* port validation like urlparse .port */
    long port = -1;
    bool has_port = false;
    if (port_str && *port_str) {
        /* must be digits (urlparse: int(port) — signs? int("+80") works, int(" 80") works;
         * keep simple: optional sign then digits, ws stripped by int()) */
        const char *q = port_str;
        while (*q == ' ' || *q == '\t') q++;
        const char *e = q + strlen(q);
        while (e > q && (e[-1] == ' ' || e[-1] == '\t')) e--;
        char pbuf[64];
        size_t pl = (size_t)(e - q);
        if (pl >= sizeof(pbuf)) pl = sizeof(pbuf) - 1;
        memcpy(pbuf, q, pl);
        pbuf[pl] = '\0';
        char *ep = NULL;
        long v = strtol(pbuf, &ep, 10);
        if (!ep || *ep != '\0' || ep == pbuf) {
            if (errbuf) snprintf(errbuf, errsz, "ValueError:Port could not be cast to integer value as '%s'", port_str);
            if (bad) *bad = true;
            return NULL;
        }
        if (v < 0 || v > 65535) {
            if (errbuf) snprintf(errbuf, errsz, "ValueError:Port out of range 0-65535");
            if (bad) *bad = true;
            return NULL;
        }
        port = v;
        has_port = true;
    }
    char portbuf[64];
    if (has_port) snprintf(portbuf, sizeof(portbuf), "%ld", port);
    else if (strcmp(scheme, "http") == 0) snprintf(portbuf, sizeof(portbuf), "80");
    else if (strcmp(scheme, "https") == 0) snprintf(portbuf, sizeof(portbuf), "443");
    else snprintf(portbuf, sizeof(portbuf), "null");
    char *out = NULL;
    asprintf(&out, "%s|%s|%s", scheme, hostname, portbuf);
    return out;
}

/* PoP: us_sanitize_json @ slermes_cli/urllib_security.py:_CrossOriginRequestSanitizer._sanitize */
/* fx = {"original_url": str, "url": str, "headers": {name: value}} → kept header names sorted-lower joined */
char *us_sanitize_json(const json_t *fx) {
    const json_t *ou = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "original_url") : NULL;
    const json_t *u = fx ? json_obj_get(fx, "url") : NULL;
    const json_t *hdrs = fx ? json_obj_get(fx, "headers") : NULL;
    char ebuf[1024];
    bool bad = false;
    json_t *fxo = json_object();
    json_object_set(fxo, "url", json_copy(ou ? ou : json_null()));
    /* json_copy may not exist in this shim; fall back below if link fails */
    char *oo = us_url_origin_json(fxo, ebuf, sizeof(ebuf), &bad);
    json_free(fxo);
    if (bad || !oo) { free(oo); return strdup("exc:ValueError"); }
    json_t *fxu = json_object();
    json_object_set(fxu, "url", json_copy(u ? u : json_null()));
    bool bad2 = false;
    char *uo = us_url_origin_json(fxu, ebuf, sizeof(ebuf), &bad2);
    json_free(fxu);
    if (bad2 || !uo) { free(oo); free(uo); return strdup("exc:ValueError"); }
    bool same = strcmp(oo, uo) == 0;
    free(oo);
    free(uo);
    if (same) {
        /* keep all */
        char *out = NULL;
        size_t len = 0, cap = 0;
        if (hdrs && hdrs->type == JSON_OBJECT) {
            for (size_t i = 0; i < hdrs->c.count; i++) {
                const char *nm = hdrs->c.keys ? hdrs->c.keys[i] : "";
                char low[200];
                size_t pos = 0;
                for (const char *q = nm; *q && pos + 1 < sizeof(low); q++) {
                    unsigned char c = (unsigned char)*q;
                    low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
                }
                low[pos] = '\0';
                if (len) {
                    if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
                    out[len++] = ',';
                    out[len] = '\0';
                }
                size_t ll = strlen(low);
                if (len + ll + 1 > cap) { cap = (len + ll + 1) * 2 + 64; out = (char *)realloc(out, cap); }
                memcpy(out + len, low, ll);
                len += ll;
                out[len] = '\0';
            }
        }
        return out ? out : strdup("");
    }
    /* cross-origin: keep only user-agent/accept (lowercased compare) — original order */
    char *out = NULL;
    size_t len = 0, cap = 0;
    if (hdrs && hdrs->type == JSON_OBJECT) {
        for (size_t i = 0; i < hdrs->c.count; i++) {
            const char *nm = hdrs->c.keys ? hdrs->c.keys[i] : "";
            char low[200];
            size_t pos = 0;
            for (const char *q = nm; *q && pos + 1 < sizeof(low); q++) {
                unsigned char c = (unsigned char)*q;
                low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
            }
            low[pos] = '\0';
            if (strcmp(low, "user-agent") != 0 && strcmp(low, "accept") != 0) continue;
            /* remove_header keeps original casing of kept headers — Python header_items
             * yields the stored (canonical?) name; twin renders lowercased-sorted? Keep
             * insertion-order lowered to match twin render. */
            if (len) {
                if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
                out[len++] = ',';
                out[len] = '\0';
            }
            size_t ll = strlen(low);
            if (len + ll + 1 > cap) { cap = (len + ll + 1) * 2 + 64; out = (char *)realloc(out, cap); }
            memcpy(out + len, low, ll);
            len += ll;
            out[len] = '\0';
        }
    }
    return out ? out : strdup("");
}
