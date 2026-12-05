/* _compat_model — keep slash-bearing model IDs only for cached clients that accept "vendor/model".
 *
 * Python (agent/auxiliary_client.py:5790):
 *   if model and "/" in model:
 *       accepts_slash = any(base_url_host_matches(str(getattr(obj,"base_url","") or ""), "openrouter.ai")
 *                           for obj in (client, getattr(client,"_client",None), getattr(client,"client",None))) \
 *                       or bool(cached_default and "/" in cached_default)
 *       if not accepts_slash: return cached_default
 *   return model or cached_default
 *
 * The three candidate objects are passed as a NULL-terminated array of base_url strings (NULL entries
 * mean "that wrapper does not exist"), which is exactly what the reference inspects.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Hostname of a URL/host, lowercased, trailing dot removed. NULL when there is no host. */
static char *cm_hostname(const char *base_url) {
    if (!base_url) return NULL;
    const char *p = base_url;
    const char *scheme = strstr(p, "://");
    if (scheme) p = scheme + 3;
    /* drop userinfo */
    const char *at = NULL;
    for (const char *q = p; *q && *q != '/'; q++) if (*q == '@') at = q;
    if (at) p = at + 1;
    size_t n = 0;
    while (p[n] && p[n] != '/' && p[n] != ':' && p[n] != '?' && p[n] != '#') n++;
    if (!n) return NULL;
    char *h = malloc(n + 1);
    if (!h) return NULL;
    for (size_t i = 0; i < n; i++) h[i] = (char)tolower((unsigned char)p[i]);
    h[n] = '\0';
    while (n && h[n - 1] == '.') h[--n] = '\0';
    if (!n) { free(h); return NULL; }
    return h;
}

/* base_url_host_matches: hostname equal to domain or a subdomain of it. NOT a substring test --
 * "evil.com/moonshot.ai" and "moonshot.ai.evil" must not match. */
static int cm_host_matches(const char *base_url, const char *domain) {
    char *h = cm_hostname(base_url);
    if (!h || !domain || !*domain) { free(h); return 0; }
    char d[256];
    size_t dn = 0;
    for (const char *p = domain; *p && dn + 1 < sizeof d; p++)
        if (!isspace((unsigned char)*p)) d[dn++] = (char)tolower((unsigned char)*p);
    d[dn] = '\0';
    while (dn && d[dn - 1] == '.') d[--dn] = '\0';
    int ok = 0;
    if (dn) {
        if (strcmp(h, d) == 0) ok = 1;
        else {
            size_t hl = strlen(h);
            if (hl > dn && h[hl - dn - 1] == '.' && strcmp(h + hl - dn, d) == 0) ok = 1;
        }
    }
    free(h);
    return ok;
}

char *aux__compat_model_resolved(const char *const base_urls[], const char *model,
                                 const char *cached_default) {
    if (model && *model && strchr(model, '/')) {
        int accepts = 0;
        for (size_t i = 0; base_urls && base_urls[i] && !accepts; i++)
            if (cm_host_matches(base_urls[i], "openrouter.ai")) accepts = 1;
        if (!accepts && cached_default && strchr(cached_default, '/')) accepts = 1;
        if (!accepts) return cached_default ? strdup(cached_default) : NULL;
    }
    if (model && *model) return strdup(model);
    return cached_default ? strdup(cached_default) : NULL;
}
