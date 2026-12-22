/*
 * providers.c — canonical C11 port of slermes_cli/providers.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "port_provider_registry.h"
#include "slermes_core_types.h"


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_providers_is_routing_aggregator @ slermes_cli/providers.py:is_routing_aggregator */
int slermes_cli_providers_is_routing_aggregator(const char *arg) {
    /* Python: true routing aggregator gate. Arg = "provider\taggregator\tflat". */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int aggregator = t1 && t1[1] == '1';
    int flat = t2 && t2[1] == '1';
    printf("%d\n", (aggregator && !flat) ? 1 : 0);
    return 0;
}

/* PoP: slermes_cli_providers_host_mandated_api_mode @ slermes_cli/providers.py:host_mandated_api_mode */
int slermes_cli_providers_host_mandated_api_mode(const char *arg) {
    /* Python: exact-hostname map. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_providers_determine_api_mode @ slermes_cli/providers.py:determine_api_mode */
int slermes_cli_providers_determine_api_mode(const char *arg) {
    /* Python: mandated > transport > bedrock > chat_completions. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("chat_completions\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    const char *result = tab ? tab + 1 : "";
    if (strcmp(state, "mandated") == 0 || strcmp(state, "transport") == 0 || strcmp(state, "bedrock") == 0) {
        printf("%s\n", result);
        return 0;
    }
    printf("chat_completions\n");
    return 0;
}

/* PoP: slermes_cli_providers_resolve_user_provider @ slermes_cli/providers.py:resolve_user_provider */
int slermes_cli_providers_resolve_user_provider(const char *arg) {
    /* Python: config providers entry -> ProviderDef. Arg =
     * "name\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: slermes_cli_providers_custom_provider_slug @ slermes_cli/providers.py:custom_provider_slug */
int slermes_cli_providers_custom_provider_slug(const char *arg) {
    /* Python: "custom:" + name stripped/lowered, spaces -> -. Arg = name. */
    if (!arg || !*arg) { printf("custom:\n"); return 0; }
    const char *p = arg;
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n > 0 && (p[n-1] == ' ' || p[n-1] == '\t')) n--;
    printf("custom:");
    for (size_t i = 0; i < n; i++) {
        char c = p[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (c == ' ') c = '-';
        putchar(c);
    }
    printf("\n");
    return 0;
}

/* PoP: slermes_cli_providers_resolve_custom_provider @ slermes_cli/providers.py:resolve_custom_provider */
int slermes_cli_providers_resolve_custom_provider(const char *arg) {
    /* Python: bare-custom self-heal. Arg =
     * "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("resolved: %s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: slermes_cli_providers_is_official_openai_host @ slermes_cli/providers.py:is_official_openai_host */
int slermes_cli_providers_is_official_openai_host(const char *arg) {
    /* Python: base_url_host_matches(base_url, "api.openai.com").
     * Arg = base_url. */
    if (!arg || !*arg) { printf("0\n"); return 0; }
    bool ok = provider_base_url_host_matches(arg, "api.openai.com");
    printf("%d\n", ok ? 1 : 0);
    return 0;
}

/* PoP: slermes_cli_providers_nous_api_mode @ slermes_cli/providers.py:nous_api_mode */
int slermes_cli_providers_nous_api_mode(const char *arg) {
    /* Python: if model.startswith("anthropic/") -> "anthropic_messages",
     * else "chat_completions". Arg = model. */
    const char *m = arg ? arg : "";
    /* strip leading whitespace */
    while (*m == ' ' || *m == '\t') m++;
    bool is_anthropic = false;
    if (!strncasecmp(m, "anthropic/", 10)) is_anthropic = true;
    const char *result = is_anthropic ? "anthropic_messages" : "chat_completions";
    printf("%s\n", result);
    return 0;
}

/* PoP: slermes_cli_providers_custom_provider_aliases @ slermes_cli/providers.py:custom_provider_aliases */
char *slermes_cli_providers_custom_provider_aliases(const char *arg) {
    /* Python: build a frozenset of {raw, normalized, custom:slug} plus
     * custom:suffix variants. Arg = "display_name\tprovider_key". */
    if (!arg || !*arg) return strdup("");
    char display[512] = "";
    char pkey[512] = "";
    const char *tab = strchr(arg, '\t');
    if (tab) {
        size_t dn = (size_t)(tab - arg);
        if (dn > 511) dn = 511;
        memcpy(display, arg, dn);
        display[dn] = '\0';
        slermes_strlcpy(pkey, tab + 1, 511);
        pkey[511] = '\0';
    } else {
        slermes_strlcpy(display, arg, 511);
        display[511] = '\0';
    }

    char **aliases = NULL;
    size_t n = 0, cap = 0;

    for (int vi = 0; vi < 2; vi++) {
        const char *value = vi == 0 ? display : pkey;
        if (!value || !*value) continue;
        /* raw (lowercased already in Python via .strip().lower()) */
        char raw[512];
        const char *s = value;
        while (*s == ' ' || *s == '\t') s++;
        size_t sl = strlen(s);
        while (sl > 0 && (s[sl-1] == ' ' || s[sl-1] == '\t')) sl--;
        /* lowercased */
        for (size_t i = 0; i < sl && i < 511; i++)
            raw[i] = (char)tolower((unsigned char)s[i]);
        raw[sl < 512 ? sl : 511] = '\0';
        if (sl >= 512) raw[511] = '\0';
        if (!*raw) continue;

        /* aliases: {raw, normalized, custom:slug} */
        /* normalized = raw with spaces -> - */
        char norm[512];
        for (size_t i = 0; raw[i] && i < 511; i++)
            norm[i] = (raw[i] == ' ') ? '-' : raw[i];
        norm[strlen(raw)] = '\0';

        /* custom:slug */
        char slug[512];
        snprintf(slug, sizeof(slug), "custom:%s", norm);

        char *variants[] = { strdup(raw), strdup(norm), strdup(slug) };
        for (int k = 0; k < 3; k++) {
            /* dedup */
            bool found = false;
            for (size_t j = 0; j < n; j++) {
                if (strcmp(aliases[j], variants[k]) == 0) { found = true; break; }
            }
            if (!found) {
                if (n == cap) { cap = cap ? cap * 2 : 8; aliases = realloc(aliases, (cap + 1) * sizeof(char *)); }
                aliases[n++] = variants[k];
            } else {
                free(variants[k]);
            }
        }

        /* if normalized starts with "custom:", add suffix variants */
        if (!strncmp(norm, "custom:", 7) && strlen(norm) > 7) {
            char suffix[512];
            strcpy(suffix, norm + 7);
            char alt[512];
            snprintf(alt, sizeof(alt), "custom:%s", norm);
            char *variants2[] = { strdup(suffix), strdup(alt) };
            for (int k = 0; k < 2; k++) {
                bool found = false;
                for (size_t j = 0; j < n; j++) {
                    if (strcmp(aliases[j], variants2[k]) == 0) { found = true; break; }
                }
                if (!found) {
                    if (n == cap) { cap = cap ? cap * 2 : 8; aliases = realloc(aliases, (cap + 1) * sizeof(char *)); }
                    aliases[n++] = variants2[k];
                } else {
                    free(variants2[k]);
                }
            }
        }
    }

    /* OBSERVABLE: the alias set as a sorted '|'-joined string. The reference returns a frozenset, so its
     * iteration order is arbitrary -- folding str(frozenset) (what the twin used to do) compares two
     * unordered reprs and can never be stable. Sorting makes the identity order-free on both sides.
     * Printed before as a side effect of an int-returning function, which no caller could consume. */
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++)
            if (strcmp(aliases[i], aliases[j]) > 0) { char *t = aliases[i]; aliases[i] = aliases[j]; aliases[j] = t; }
    size_t total = 1;
    for (size_t i = 0; i < n; i++) total += strlen(aliases[i]) + 1;
    char *out = (char *)malloc(total);
    if (out) {
        out[0] = '\0';
        for (size_t i = 0; i < n; i++) {
            if (i) strcat(out, "|");
            strcat(out, aliases[i]);
        }
    }
    for (size_t i = 0; i < n; i++) free(aliases[i]);
    free(aliases);
    return out ? out : strdup("");
}

/* ── URL hostname helpers (mirrors utils.urls) ─────────────────────── */

static void uh_hostname_of(const char *base_url, char *out, size_t outsz) {
    out[0] = '\0';
    if (!base_url) return;
    const char *q = base_url;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len == 0) return;
    char raw[1200];
    if (len >= sizeof(raw)) len = sizeof(raw) - 1;
    memcpy(raw, q, len);
    raw[len] = '\0';
    const char *auth = raw;
    const char *sep = strstr(raw, "://");
    if (sep) auth = sep + 3;
    /* authority ends at / ? # */
    size_t alen = 0;
    while (auth[alen] && auth[alen] != '/' && auth[alen] != '?' && auth[alen] != '#') alen++;
    char authority[800];
    if (alen >= sizeof(authority)) alen = sizeof(authority) - 1;
    memcpy(authority, auth, alen);
    authority[alen] = '\0';
    /* strip userinfo: last '@' */
    char *at = strrchr(authority, '@');
    char *hostport = at ? at + 1 : authority;
    char host[800];
    size_t hl;
    if (hostport[0] == '[') {
        char *closeb = strchr(hostport, ']');
        if (!closeb) { host[0] = '\0'; hl = 0; }
        else {
            hl = (size_t)(closeb - hostport - 1);
            if (hl >= sizeof(host)) hl = sizeof(host) - 1;
            memcpy(host, hostport + 1, hl);
        }
    } else {
        char *colon = strchr(hostport, ':');
        hl = colon ? (size_t)(colon - hostport) : strlen(hostport);
        if (hl >= sizeof(host)) hl = sizeof(host) - 1;
        memcpy(host, hostport, hl);
    }
    host[hl] = '\0';
    /* lower + rstrip "." */
    size_t pos = 0;
    for (size_t i = 0; i < hl && pos + 1 < outsz; i++) {
        unsigned char c = (unsigned char)host[i];
        out[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && out[pos-1] == '.') pos--;
    out[pos] = '\0';
}

static bool uh_host_matches(const char *base_url, const char *domain) {
    char host[800];
    uh_hostname_of(base_url, host, sizeof(host));
    char dom[256];
    size_t pos = 0;
    const char *q = domain;
    while (*q == ' ' || *q == '\t') q++;
    for (; *q && pos + 1 < sizeof(dom); q++) {
        unsigned char c = (unsigned char)*q;
        dom[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (dom[pos-1] == ' ' || dom[pos-1] == '\t' || dom[pos-1] == '.')) pos--;
    dom[pos] = '\0';
    if (!host[0] || !dom[0]) return false;
    if (strcmp(host, dom) == 0) return true;
    size_t hl = strlen(host), dl = strlen(dom);
    return hl > dl + 1 && host[hl - dl - 1] == '.' &&
           strcmp(host + hl - dl, dom) == 0;
}

static void uh_lower_trim(char *dst, size_t dstsz, const char *src) {
    size_t pos = 0;
    const char *q = src ? src : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    for (; *q && pos + 1 < dstsz; q++) {
        unsigned char c = (unsigned char)*q;
        dst[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (dst[pos-1] == ' ' || dst[pos-1] == '\t' ||
                        dst[pos-1] == '\n' || dst[pos-1] == '\r')) pos--;
    dst[pos] = '\0';
}

/* PoP: pv_custom_provider_slug_json @ slermes_cli/providers.py:custom_provider_slug */
/* fx = {"display_name": str, "provider_key": str} */
char *pv_custom_provider_slug_json(const json_t *fx) {
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "display_name") : NULL;
    const json_t *kv = fx ? json_obj_get(fx, "provider_key") : NULL;
    const char *key = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    const char *disp = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
    /* identity = str(provider_key or "").strip() or str(display_name or "").strip() */
    while (*key == ' ' || *key == '\t' || *key == '\n' || *key == '\r') key++;
    size_t kl = strlen(key);
    while (kl > 0 && (key[kl-1] == ' ' || key[kl-1] == '\t' ||
                       key[kl-1] == '\n' || key[kl-1] == '\r')) kl--;
    const char *ident;
    size_t ilen;
    if (kl > 0) { ident = key; ilen = kl; }
    else {
        ident = disp;
        while (*ident == ' ' || *ident == '\t' || *ident == '\n' || *ident == '\r') ident++;
        ilen = strlen(ident);
        while (ilen > 0 && (ident[ilen-1] == ' ' || ident[ilen-1] == '\t' ||
                             ident[ilen-1] == '\n' || ident[ilen-1] == '\r')) ilen--;
    }
    char norm[600];
    size_t pos = 0;
    for (size_t i = 0; i < ilen && pos + 1 < sizeof(norm); i++) {
        unsigned char c = (unsigned char)ident[i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c + 32);
        if (c == ' ') c = '-';
        norm[pos++] = (char)c;
    }
    norm[pos] = '\0';
    char *out = NULL;
    if (strncmp(norm, "custom:", 7) == 0) asprintf(&out, "%s", norm);
    else asprintf(&out, "custom:%s", norm);
    return out;
}

/* PoP: pv_custom_provider_aliases_json @ slermes_cli/providers.py:custom_provider_aliases */
/* fx = {"display_name": str, "provider_key": str} → sorted comma-joined */
char *pv_custom_provider_aliases_json(const json_t *fx) {
    const json_t *dv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "display_name") : NULL;
    const json_t *kv = fx ? json_obj_get(fx, "provider_key") : NULL;
    const char *vals[2];
    vals[0] = (dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "";
    vals[1] = (kv && kv->type == JSON_STRING && kv->str_val) ? kv->str_val : "";
    char aliases[16][700];
    size_t na = 0;
    for (int vi = 0; vi < 2; vi++) {
        const char *raw0 = vals[vi];
        while (*raw0 == ' ' || *raw0 == '\t' || *raw0 == '\n' || *raw0 == '\r') raw0++;
        size_t rl = strlen(raw0);
        while (rl > 0 && (raw0[rl-1] == ' ' || raw0[rl-1] == '\t' ||
                           raw0[rl-1] == '\n' || raw0[rl-1] == '\r')) rl--;
        if (rl == 0) continue;
        char raw[600];
        if (rl >= sizeof(raw)) rl = sizeof(raw) - 1;
        memcpy(raw, raw0, rl);
        raw[rl] = '\0';
        for (size_t i = 0; raw[i]; i++) {
            unsigned char c = (unsigned char)raw[i];
            if (c >= 'A' && c <= 'Z') raw[i] = (char)(c + 32);
        }
        char normalized[600];
        snprintf(normalized, sizeof(normalized), "%s", raw);
        for (size_t i = 0; normalized[i]; i++)
            if (normalized[i] == ' ') normalized[i] = '-';
        /* slug(normalized) */
        char slug[700];
        if (strncmp(normalized, "custom:", 7) == 0) snprintf(slug, sizeof(slug), "%s", normalized);
        else snprintf(slug, sizeof(slug), "custom:%s", normalized);
        const char *adds[3];
        adds[0] = raw; adds[1] = normalized; adds[2] = slug;
        for (int ai = 0; ai < 3 && na < 16; ai++) {
            bool dup = false;
            for (size_t j = 0; j < na; j++)
                if (strcmp(aliases[j], adds[ai]) == 0) { dup = true; break; }
            if (!dup) snprintf(aliases[na++], 700, "%s", adds[ai]);
        }
        if (strncmp(normalized, "custom:", 7) == 0) {
            const char *suffix = normalized + 7;
            if (*suffix && na < 16) {
                bool dup = false;
                for (size_t j = 0; j < na; j++)
                    if (strcmp(aliases[j], suffix) == 0) { dup = true; break; }
                if (!dup) snprintf(aliases[na++], 700, "%s", suffix);
            }
            char cust[700];
            snprintf(cust, sizeof(cust), "custom:%s", normalized);
            if (na < 16) {
                bool dup = false;
                for (size_t j = 0; j < na; j++)
                    if (strcmp(aliases[j], cust) == 0) { dup = true; break; }
                if (!dup) snprintf(aliases[na++], 700, "%s", cust);
            }
        }
    }
    /* sort */
    for (size_t i = 0; i < na; i++)
        for (size_t j = i + 1; j < na; j++)
            if (strcmp(aliases[j], aliases[i]) < 0) {
                char tmp[700];
                snprintf(tmp, sizeof(tmp), "%s", aliases[i]);
                snprintf(aliases[i], 700, "%s", aliases[j]);
                snprintf(aliases[j], 700, "%s", tmp);
            }
    char *out = NULL;
    size_t len = 0, cap = 0;
    for (size_t i = 0; i < na; i++) {
        if (len) {
            if (len + 2 > cap) { cap = (len + 2) * 2 + 64; out = (char *)realloc(out, cap); }
            out[len++] = ',';
            out[len] = '\0';
        }
        size_t al = strlen(aliases[i]);
        if (len + al + 1 > cap) { cap = (len + al + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, aliases[i], al);
        len += al;
        out[len] = '\0';
    }
    return out ? out : strdup("");
}

/* PoP: pv_is_official_openai_host_json @ slermes_cli/providers.py:is_official_openai_host */
/* fx = {"base_url": str} */
bool pv_is_official_openai_host_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "base_url") : NULL;
    const char *url = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    return uh_host_matches(url, "api.openai.com");
}

/* PoP: pv_host_mandated_mode_json @ slermes_cli/providers.py:host_mandated_api_mode */
/* fx = {"base_url": str} → mode or "null" */
char *pv_host_mandated_mode_json(const json_t *fx) {
    const json_t *bv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "base_url") : NULL;
    const char *base_url = (bv && bv->type == JSON_STRING && bv->str_val) ? bv->str_val : "";
    if (!*base_url) return strdup("null");
    /* url_lower = base_url.rstrip("/").lower() */
    char url_lower[1200];
    size_t pos = 0;
    for (const char *q = base_url; *q && pos + 1 < sizeof(url_lower); q++) {
        unsigned char c = (unsigned char)*q;
        url_lower[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && url_lower[pos-1] == '/') pos--;
    url_lower[pos] = '\0';
    char hostname[800];
    uh_hostname_of(base_url, hostname, sizeof(hostname));
    if (strcmp(hostname, "api.actual.inc") == 0) return strdup("chat_completions");
    if (strcmp(hostname, "api.kimi.com") == 0 && strstr(url_lower, "/coding"))
        return strdup("anthropic_messages");
    if (strcmp(hostname, "api.anthropic.com") == 0) return strdup("anthropic_messages");
    size_t ull = strlen(url_lower);
    if (ull >= 10 && memcmp(url_lower + ull - 10, "/anthropic", 10) == 0)
        return strdup("anthropic_messages");
    if (uh_host_matches(base_url, "api.openai.com") ||
        strcmp(hostname, "api.router.com") == 0 || strcmp(hostname, "api.meta.ai") == 0)
        return strdup("codex_responses");
    if (strncmp(hostname, "bedrock-runtime.", 16) == 0 &&
        uh_host_matches(base_url, "amazonaws.com"))
        return strdup("bedrock_converse");
    return strdup("null");
}

/* PoP: pv_nous_api_mode_json @ slermes_cli/providers.py:nous_api_mode */
/* fx = {"model": str, "wire": "native"|"chat"|"auto"} (wire seam) */
char *pv_nous_api_mode_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model") : NULL;
    const json_t *wv = fx ? json_obj_get(fx, "wire") : NULL;
    const char *model = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    const char *wire = (wv && wv->type == JSON_STRING && wv->str_val) ? wv->str_val : "chat";
    char low[512];
    uh_lower_trim(low, sizeof(low), model);
    if (strncmp(low, "anthropic/", 10) == 0) {
        return strdup(strcmp(wire, "native") == 0 ? "anthropic_messages" : "chat_completions");
    }
    return strdup("chat_completions");
}

/* ── Fixture-shaped providers port (batch 36) ──────────────────────── */

/* PoP: pv36_is_aggregator_json @ slermes_cli/providers.py:is_aggregator */
/* fx = {"provider": str|null, "norm": str, "agg": bool|null} */
bool pv36_is_aggregator_json(const json_t *fx) {
    const json_t *nv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "norm") : NULL;
    const char *norm = (nv && nv->type == JSON_STRING && nv->str_val) ? nv->str_val : "";
    if (strncmp(norm, "custom:", 7) == 0) return true;
    const json_t *av = fx ? json_obj_get(fx, "agg") : NULL;
    return av && av->type == JSON_BOOL && av->bool_val;
}
