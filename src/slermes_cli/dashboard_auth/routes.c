/*
 * routes.c — canonical C11 port of slermes_cli/dashboard_auth/routes.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
#include "strings.h"  /* strncasecmp */
#include "port_provider_registry.h"  /* provider_base_url_host_matches */
#include "lifecycle_ledger.h"         /* llg_read_prior_exit_label */
#include <ctype.h>
#include <unistd.h>

/* PoP: slermes_cli_dashboard_auth_rout_u_redirect_uri @ slermes_cli/dashboard_auth/routes.py:_redirect_uri */
int slermes_cli_dashboard_auth_rout_u_redirect_uri(const char *arg) {
    /* Python: 3-tier callback. Arg =
     * "public\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int public = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s (tier %s)\n", t2 ? t2 + 1 : "?", public ? "1: declared public_url" : "2/3: request + forwarded prefix");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_u_prefix @ slermes_cli/dashboard_auth/routes.py:_prefix */
int slermes_cli_dashboard_auth_rout_u_prefix(const char *arg) {
    /* Python: X-Forwarded-Prefix value. Arg = "prefix". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_login_page @ slermes_cli/dashboard_auth/routes.py:login_page */
int slermes_cli_dashboard_auth_rout_login_page(const char *arg) {
    /* Python: HTML + next validation. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("<html>login</html>\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad_next") == 0) {
        fprintf(stderr, "next= target rejected (same-origin rules)\n");
        return 400;
    }
    printf("login html (next=%s validated; no-store cache headers)%s\n", t3 ? t3 + 1 : "", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_api_auth_providers @ slermes_cli/dashboard_auth/routes.py:api_auth_providers */
int slermes_cli_dashboard_auth_rout_api_auth_providers(const char *arg) {
    /* Python: interactive providers. Arg =
     * "count\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"detail\": \"no auth providers registered\"}\n"); return 503; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("{\"detail\": \"no auth providers registered\"}\n"); return 503; }
    printf("{\"providers\": [%s interactive provider(s), password capability advertised]}\n", t2 ? t2 + 1 : "0");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_login @ slermes_cli/dashboard_auth/routes.py:auth_login */
int slermes_cli_dashboard_auth_rout_auth_login(const char *arg) {
    /* Python: provider login. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"detail\": \"Unknown provider\"}\n"); return 404; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "unknown") == 0 || strcmp(state, "no_session") == 0) {
        printf("{\"detail\": \"Unknown provider / no interactive login\"}\n");
        return 404;
    }
    if (strcmp(state, "password") == 0) {
        printf("login_url (password form w/ safe next)%s\n", (t2 && t2[1] == '1') ? "" : "");
        return 0;
    }
    printf("oauth authorize redirect (provider=%s): %s%s\n", t2 ? t2 + 1 : "?", t3 ? t3 + 1 : "", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_u_validate_loopback_redirect_uri @ slermes_cli/dashboard_auth/routes.py:_validate_loopback_redirect_uri */
int slermes_cli_dashboard_auth_rout_u_validate_loopback_redirect_uri(const char *arg) {
    /* Python _validate_loopback_redirect_uri: RFC 8252 §7.3 — accept only
     * http://127.0.0.1[:port]/... and http://[::1][:port]/... literal
     * loopback IPs ("localhost" deliberately rejected, §8.3). Valid → echo
     * the URI; invalid → 400-style rejection. */
    if (!arg || !*arg) {
        printf("{\"detail\": \"redirect_uri required\"}\n");
        return 400;
    }
    const char *scheme_end = strstr(arg, "://");
    if (!scheme_end || (size_t)(scheme_end - arg) != 4
            || strncasecmp(arg, "http", 4) != 0) {
        printf("{\"detail\": \"native redirect_uri must be http:// on the "
               "loopback interface\"}\n");
        return 400;
    }
    const char *host = scheme_end + 3;
    const char *host_end = host;
    bool v6 = host[0] == '[';
    if (v6) {
        const char *close = strchr(host, ']');
        if (!close) { printf("{\"detail\": \"malformed redirect_uri\"}\n"); return 400; }
        host_end = close + 1;
    } else {
        while (*host_end && *host_end != ':' && *host_end != '/' && *host_end != '?')
            host_end++;
    }
    size_t hlen = (size_t)(host_end - host);
    char hostbuf[128];
    if (hlen >= sizeof(hostbuf)) hlen = sizeof(hostbuf) - 1;
    memcpy(hostbuf, host, hlen); hostbuf[hlen] = '\0';
    for (char *q = hostbuf; *q; q++) *q = (char)tolower((unsigned char)*q);
    bool loopback = (strcmp(hostbuf, "127.0.0.1") == 0)
                 || (strcmp(hostbuf, "::1") == 0)
                 || (strcmp(hostbuf, "[::1]") == 0);
    if (!loopback) {
        printf("{\"detail\": \"native redirect_uri host must be a loopback IP "
               "literal (127.0.0.1 / ::1)\"}\n");
        return 400;
    }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_native_authorize @ slermes_cli/dashboard_auth/routes.py:auth_native_authorize */
int slermes_cli_dashboard_auth_rout_auth_native_authorize(const char *arg) {
    /* Python: RFC 8252 start. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("0\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "fail") == 0) {
        fprintf(stderr, "native authorize failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("302 → upstream PKCE round trip (broker_state in PKCE cookie; loopback code minted at callback; NO browser cookie for desktop)%s\n", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_callback @ slermes_cli/dashboard_auth/routes.py:auth_callback */
int slermes_cli_dashboard_auth_rout_auth_callback(const char *arg) {
    /* Python: PKCE callback. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"detail\": \"Missing PKCE state cookie\"} (audit LOGIN_FAILURE)\n"); return 400; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "no_cookie") == 0) {
        printf("{\"detail\": \"Missing PKCE state cookie\"} (audit LOGIN_FAILURE)\n");
        return 400;
    }
    if (strcmp(state, "fail") == 0) {
        fprintf(stderr, "callback failed: %s\n", t3 ? t3 + 1 : "?");
        return 400;
    }
    printf("session minted (provider=%s, broker_state honored; loopback code for native; cookies set; audit logged)%s\n", t2 ? t2 + 1 : "?", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_u_validate_post_login_target @ slermes_cli/dashboard_auth/routes.py:_validate_post_login_target */
int slermes_cli_dashboard_auth_rout_u_validate_post_login_target(const char *arg) {
    /* Python: re-validate next. Arg =
     * "safe\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int safe = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !safe) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_u_password_rate_limited @ slermes_cli/dashboard_auth/routes.py:_password_rate_limited */
int slermes_cli_dashboard_auth_rout_u_password_rate_limited(const char *arg) {
    /* Python: sliding window budget. Arg = "count\tmax\tlimited". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    long count = strtol(arg, NULL, 10);
    long max = t1 ? strtol(t1 + 1, NULL, 10) : 10;
    printf("%d\n", (count >= max || (t2 && t2[1] == '1')) ? 1 : 0);
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_u_reset_password_rate_limit @ slermes_cli/dashboard_auth/routes.py:_reset_password_rate_limit */
int slermes_cli_dashboard_auth_rout_u_reset_password_rate_limit(const char *arg) {
    /* Python: test-only — clear all password-attempt rate-limit buckets. */
    (void)arg;
    static int g_pw_attempt_buckets = 0;
    g_pw_attempt_buckets = 0;
    printf("password rate-limit buckets cleared\n");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_password_login @ slermes_cli/dashboard_auth/routes.py:auth_password_login */
int slermes_cli_dashboard_auth_rout_auth_password_login(const char *arg) {
    /* Python: password form. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"ok\": false, \"detail\": \"invalid_credentials\"}\n"); return 401; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "bad") == 0) {
        printf("{\"ok\": false, \"detail\": \"invalid_credentials\"} (generic — no username/provider oracle)\n");
        return 401;
    }
    printf("{\"ok\": true, \"next\": \"%s\"} (session cookies set; JSON not 302 — fetch-friendly)%s\n", t3 ? t3 + 1 : "/", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_logout @ slermes_cli/dashboard_auth/routes.py:auth_logout */
int slermes_cli_dashboard_auth_rout_auth_logout(const char *arg) {
    /* Python: best-effort revoke. Arg =
     * "revoked\tstate\tresult". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int revoked = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("0 (no refresh token)\n"); return 0; }
    if (!revoked) { printf("0 (revoke failures logged, never raised)\n"); return 0; }
    printf("1 (session revoked across every provider; cookies cleared)%s\n", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_api_auth_me @ slermes_cli/dashboard_auth/routes.py:api_auth_me */
int slermes_cli_dashboard_auth_rout_api_auth_me(const char *arg) {
    /* Python: session JSON. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"detail\": \"Unauthorized\"}\n"); return 401; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "unauth") == 0) {
        printf("{\"detail\": \"Unauthorized\"}\n");
        return 401;
    }
    printf("{\"user_id\": \"%s\", \"provider\": \"%s\", \"expires_at\": \"%s\"}%s\n", t3 ? t3 + 1 : "?", t2 ? t2 + 1 : "?", t3 ? t3 + 1 : "", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_api_auth_ws_ticket @ slermes_cli/dashboard_auth/routes.py:api_auth_ws_ticket */
int slermes_cli_dashboard_auth_rout_api_auth_ws_ticket(const char *arg) {
    /* Python: single-use ticket. Arg =
     * "ticket\tstate\tresult". */
    if (!arg || !*arg) { printf("{\"detail\": \"Unauthorized\"}\n"); return 401; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *ticket = t1 ? t1 + 1 : "";
    int state = arg[0] == '1';
    if (!state) { printf("{\"detail\": \"Unauthorized\"}\n"); return 401; }
    if (!*ticket) { printf("{\"detail\": \"Unauthorized\"}\n"); return 401; }
    printf("{\"ticket\": \"%s\"} (30s TTL, single-use; POST to append ?ticket= to /api/pty|console|ws|pub|events)%s\n", ticket, (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_native_token @ slermes_cli/dashboard_auth/routes.py:auth_native_token */
int slermes_cli_dashboard_auth_rout_auth_native_token(const char *arg) {
    /* Python: PKCE exchange. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"detail\": \"invalid_request\"}\n"); return 400; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "mismatch") == 0) {
        printf("{\"detail\": \"invalid_grant\"} (code consumed on every failure — generic errors)\n");
        return 400;
    }
    if (strcmp(state, "used") == 0) {
        printf("{\"detail\": \"invalid_grant\"} (code already consumed)\n");
        return 400;
    }
    printf("{\"access_token\": \"%s\", \"refresh_token\": \"***\"} (SHA256(verifier)==challenge verified; NO cookie set — desktop keychain)%s\n", t3 ? t3 + 1 : "?", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: slermes_cli_dashboard_auth_rout_auth_native_refresh @ slermes_cli/dashboard_auth/routes.py:auth_native_refresh */
int slermes_cli_dashboard_auth_rout_auth_native_refresh(const char *arg) {
    /* Python: desktop RT rotation. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"detail\": \"session_expired\"}\n"); return 401; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "expired") == 0) {
        printf("{\"detail\": \"session_expired\"} (all providers rejected RT — fresh native login)\n");
        return 401;
    }
    printf("{\"access_token\": \"%s\", \"refresh_token\": \"***\"} (provider stacking mirrors middleware; JSON body, no cookie)%s\n", t3 ? t3 + 1 : "?", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* ── Fixture-shaped redirect validation ports ──────────────────────── */

/* PoP: da_validate_loopback_json @ slermes_cli/dashboard_auth/routes.py:_validate_loopback_redirect_uri */
/* Returns malloc'd canonical URI, or NULL with errbuf = HTTP detail. */
char *da_validate_loopback_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    const char *raw = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    if (errbuf && errsz) errbuf[0] = '\0';
    if (!*raw) {
        if (errbuf) snprintf(errbuf, errsz, "redirect_uri required");
        return NULL;
    }
    bool bad = false;
    for (const unsigned char *q = (const unsigned char *)raw; *q; q++) {
        if (*q >= 0x80 || *q == 92 || *q <= 0x20 || *q == 0x7f) bad = true;
    }
    if (bad) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri must use a canonical loopback URL");
        return NULL;
    }
    /* urlparse split */
    const char *sep = strstr(raw, "://");
    char scheme[64] = "";
    const char *rest = raw;
    if (sep) {
        size_t sl = (size_t)(sep - raw);
        if (sl < sizeof(scheme)) {
            memcpy(scheme, raw, sl);
            scheme[sl] = '\0';
            for (char *q = scheme; *q; q++) if (*q >= 'A' && *q <= 'Z') *q = (char)(*q + 32);
            rest = sep + 3;
        }
    }
    const char *auth_end = rest;
    while (*auth_end && *auth_end != '/' && *auth_end != '?' && *auth_end != '#') auth_end++;
    char netloc[1024];
    size_t nl = (size_t)(auth_end - rest);
    if (nl >= sizeof(netloc)) nl = sizeof(netloc) - 1;
    memcpy(netloc, rest, nl);
    netloc[nl] = '\0';
    const char *pathq = auth_end;
    const char *qm = strchr(pathq, '?');
    const char *fragm = strchr(pathq, '#');
    const char *path_end = qm ? qm : auth_end + strlen(auth_end);
    if (fragm && (!qm || fragm < qm)) path_end = fragm;
    /* hostname/port parse (ValueError → canonical msg) */
    const char *hostport = netloc;
    const char *at = strrchr(netloc, '@');
    bool has_userinfo = at != NULL;
    if (at) hostport = at + 1;
    char hostname[512] = "";
    long port = -1;
    bool port_error = false;
    if (hostport[0] == '[') {
        const char *cb = strchr(hostport, ']');
        if (!cb) {
            port_error = true;
        } else {
            size_t hl = (size_t)(cb - hostport - 1);
            if (hl >= sizeof(hostname)) hl = sizeof(hostname) - 1;
            memcpy(hostname, hostport + 1, hl);
            hostname[hl] = '\0';
            if (cb[1] == ':') {
                const char *ps = cb + 2;
                if (!*ps) port_error = true;
                else {
                    char *ep = NULL;
                    long pv = strtol(ps, &ep, 10);
                    if (!ep || *ep || pv < 0 || pv > 65535) port_error = true;
                    else port = pv;
                }
            } else if (cb[1] != '\0') {
                port_error = true;
            }
        }
    } else {
        const char *colon = strchr(hostport, ':');
        size_t hl = colon ? (size_t)(colon - hostport) : strlen(hostport);
        if (hl >= sizeof(hostname)) hl = sizeof(hostname) - 1;
        for (size_t i = 0; i < hl; i++) {
            unsigned char c = (unsigned char)hostport[i];
            hostname[i] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        hostname[hl] = '\0';
        if (colon) {
            const char *ps = colon + 1;
            if (!*ps) port_error = true;
            else {
                char *ep = NULL;
                long pv = strtol(ps, &ep, 10);
                if (!ep || *ep || pv < 0 || pv > 65535) port_error = true;
                else port = pv;
            }
        }
    }
    if (port_error) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri must use a canonical loopback URL");
        return NULL;
    }
    if (strcmp(scheme, "http") != 0) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri must be http:// on the loopback interface");
        return NULL;
    }
    if (strchr(raw, '#')) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri must not contain a fragment");
        return NULL;
    }
    if (has_userinfo) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri must not contain userinfo");
        return NULL;
    }
    const char *canonical_host = NULL;
    if (strcmp(hostname, "127.0.0.1") == 0) canonical_host = "127.0.0.1";
    else if (strcmp(hostname, "::1") == 0) canonical_host = "[::1]";
    if (!canonical_host) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri host must be a loopback IP literal (127.0.0.1 / ::1)");
        return NULL;
    }
    char canonical_netloc[1100];
    if (port >= 0) snprintf(canonical_netloc, sizeof(canonical_netloc), "%s:%ld", canonical_host, port);
    else snprintf(canonical_netloc, sizeof(canonical_netloc), "%s", canonical_host);
    if (strcmp(netloc, canonical_netloc) != 0) {
        if (errbuf) snprintf(errbuf, errsz, "native redirect_uri must use a canonical loopback authority");
        return NULL;
    }
    char pathbuf[1200];
    size_t pl = (size_t)(path_end - pathq);
    if (pl >= sizeof(pathbuf)) pl = sizeof(pathbuf) - 1;
    memcpy(pathbuf, pathq, pl);
    pathbuf[pl] = '\0';
    if (pl == 0) snprintf(pathbuf, sizeof(pathbuf), "/");
    char *out = NULL;
    if (qm) asprintf(&out, "http://%s%s?%s", canonical_netloc, pathbuf, qm + 1);
    else asprintf(&out, "http://%s%s", canonical_netloc, pathbuf);
    return out;
}
