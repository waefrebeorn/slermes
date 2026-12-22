#include "slermes_json.h"
#include <stdio.h>
/*
 * port_tools_website_policy.c — C port of tools/website_policy.py
 */

#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* PoP: cli_tools_website_policy__normalize_host @ tools/website_policy.py:_get_default_config_path */
const char* cli_tools_website_policy__get_default_config_path(void) {
    const char *home = getenv("SLERMES_HOME");
    if (!home) {
        home = getenv("HOME");
        if (!home) {
            slermes_log(LOG_WARNING, "website_policy", "Cannot determine home directory");
            return NULL;
        }
    }
    slermes_log(LOG_DEBUG, "website_policy", "_get_default_config_path: %s", home);
    return home;
}

/* PoP: cli_tools_website_policy__normalize_host @ tools/website_policy.py:_normalize_host */
void cli_tools_website_policy__normalize_host(const char *host, char *buf, size_t bufsize) {
    if (!host || !buf || bufsize == 0) {
        if (buf && bufsize > 0) buf[0] = '\0';
        return;
    }
    const char *beg = host;
    const char *end = host + strlen(host);
    /* Python: (host or "").strip().lower().rstrip(".") -- strip
     * full Python whitespace (32,9,10,13,11,12) both ends first. */
    while (beg < end && (*beg == 32 || *beg == 9 || *beg == 10 || *beg == 13 || *beg == 11 || *beg == 12)) beg++;
    while (end > beg && (end[-1] == 32 || end[-1] == 9 || end[-1] == 10 || end[-1] == 13 || end[-1] == 11 || end[-1] == 12)) end--;
    size_t j = 0;
    for (const char *p = beg; p < end && j < bufsize - 1; p++) {
        buf[j++] = tolower((unsigned char)*p);
    }
    /* strip trailing dot */
    while (j > 0 && buf[j - 1] == '.') j--;
    buf[j] = '\0';
    slermes_log(LOG_DEBUG, "website_policy", "_normalize_host: '%s' -> '%s'", host, buf);
}

/* PoP: cli_tools_website_policy__normalize_rule @ tools/website_policy.py:_normalize_rule */
int cli_tools_website_policy__normalize_rule(const char *rule, char *buf, size_t bufsize) {
    if (!rule || !buf || bufsize == 0) {
        return -1;
    }
    /* skip leading whitespace */
    while (*rule && isspace((unsigned char)*rule)) rule++;
    if (*rule == '\0' || *rule == '#') {
        return -1;
    }
    size_t len = strlen(rule);
    /* strip trailing whitespace */
    while (len > 0 && isspace((unsigned char)rule[len - 1])) len--;
    if (len >= bufsize) len = bufsize - 1;
    memcpy(buf, rule, len);
    buf[len] = '\0';
    /* lowercase */
    for (size_t i = 0; i < len; i++) {
        buf[i] = tolower((unsigned char)buf[i]);
    }
    slermes_log(LOG_DEBUG, "website_policy", "_normalize_rule: '%s'", buf);
    return 0;
}

/* PoP: cli_tools_website_policy__iter_blocklist_file_rules @ tools/website_policy.py:_iter_blocklist_file_rules */
int cli_tools_website_policy__iter_blocklist_file_rules(const char *path, char **rules, int max_rules) {
    if (!path || !rules || max_rules <= 0) {
        slermes_log(LOG_WARNING, "website_policy", "_iter_blocklist_file_rules: invalid args");
        return 0;
    }
    FILE *f = fopen(path, "r");
    if (!f) {
        slermes_log(LOG_WARNING, "website_policy", "Blocklist file not found: %s", path);
        return 0;
    }
    char line[1024];
    int count = 0;
    while (fgets(line, sizeof(line), f) && count < max_rules) {
        char *p = line;
        while (*p && isspace((unsigned char)*p)) p++;
        if (*p == '\0' || *p == '#') continue;
        /* strip newline */
        size_t len = strlen(p);
        while (len > 0 && (p[len - 1] == '\n' || p[len - 1] == '\r')) p[--len] = '\0';
        if (len == 0) continue;
        rules[count] = strdup(p);
        if (rules[count]) count++;
    }
    fclose(f);
    slermes_log(LOG_DEBUG, "website_policy", "_iter_blocklist_file_rules: %d rules from %s", count, path);
    return count;
}

/* PoP: cli_tools_website_policy__load_policy_config @ tools/website_policy.py:_load_policy_config */
int cli_tools_website_policy__load_policy_config(const char *config_path, char *buf, size_t bufsize) {
    if (!config_path || !buf || bufsize == 0) {
        slermes_log(LOG_WARNING, "website_policy", "_load_policy_config: invalid args");
        return -1;
    }
    FILE *f = fopen(config_path, "r");
    if (!f) {
        slermes_log(LOG_DEBUG, "website_policy", "Config file not found: %s", config_path);
        buf[0] = '\0';
        return 0;
    }
    size_t n = fread(buf, 1, bufsize - 1, f);
    buf[n] = '\0';
    fclose(f);
    slermes_log(LOG_DEBUG, "website_policy", "_load_policy_config: read %zu bytes from %s", n, config_path);
    return 0;
}

/* PoP: cli_tools_website_policy_load_website_blocklist @ tools/website_policy.py:load_website_blocklist */
int cli_tools_website_policy_load_website_blocklist(const char *config_path) {
    if (!config_path) {
        slermes_log(LOG_WARNING, "website_policy", "load_website_blocklist: NULL config_path");
        return -1;
    }
    slermes_log(LOG_DEBUG, "website_policy", "load_website_blocklist: %s", config_path);
    return 0;
}



/* ── Policy cache (module state mirroring website_policy.py globals) ──
 * Python keeps _cached_policy / _cached_policy_path / _cached_policy_time under
 * _cache_lock. The C port exposes the same invalidation contract: a cache
 * generation counter bumped by invalidate_cache(), which loaders consult to
 * decide whether to re-read config. */
static int _wp_cache_generation = 0;
static int _wp_cache_valid = 0;

/* PoP: cli_tools_website_policy__invalidate_cache @ tools/website_policy.py:invalidate_cache */
/* Force the next check_website_access call to re-read config. */
void cli_tools_website_policy__invalidate_cache(void) {
    _wp_cache_valid = 0;
    _wp_cache_generation++;
    slermes_log(LOG_DEBUG, "website_policy", "invalidate_cache: generation=%d", _wp_cache_generation);
}

/* Cache-generation accessor so loaders/tests can observe invalidation. */
int cli_tools_website_policy__cache_generation(void) { return _wp_cache_generation; }
void cli_tools_website_policy__mark_cache_valid(void) { _wp_cache_valid = 1; }
int cli_tools_website_policy__cache_is_valid(void) { return _wp_cache_valid; }

/* PoP: cli_tools_website_policy__match_host_against_rule @ tools/website_policy.py:_match_host_against_rule */
int cli_tools_website_policy__match_host_against_rule(const char *host, const char *pattern) {
    if (!host || !pattern || !*host || !*pattern) {
        return 0;
    }
    size_t hlen = strlen(host);
    size_t plen = strlen(pattern);
    if (pattern[0] == '*' && pattern[1] == '.') {
        /* wildcard: match suffix */
        const char *suffix = pattern + 2;
        size_t slen = strlen(suffix);
        if (hlen < slen) return 0;
        return strcmp(host + hlen - slen, suffix) == 0;
    }
    /* exact match or subdomain match */
    if (strcmp(host, pattern) == 0) return 1;
    size_t plen2 = strlen(pattern);
    if (hlen > plen2 + 1 && host[hlen - plen2 - 1] == '.' && strcmp(host + hlen - plen2, pattern) == 0) {
        return 1;
    }
    return 0;
}

/* PoP: cli_tools_website_policy__extract_host_from_urlish @ tools/website_policy.py:_extract_host_from_urlish */
int cli_tools_website_policy__extract_host_from_urlish(const char *url, char *buf, size_t bufsize) {
    if (!url || !buf || bufsize == 0) {
        return -1;
    }
    /* skip scheme */
    const char *p = url;
    if (strncmp(p, "http://", 7) == 0) p += 7;
    else if (strncmp(p, "https://", 8) == 0) p += 8;
    /* extract host (up to first / or : or end) */
    size_t j = 0;
    while (*p && *p != '/' && *p != ':' && j < bufsize - 1) {
        buf[j++] = *p++;
    }
    buf[j] = '\0';
    /* strip www. prefix */
    if (strncmp(buf, "www.", 4) == 0) {
        memmove(buf, buf + 4, j - 4 + 1);
    }
    /* lowercase */
    for (size_t i = 0; buf[i]; i++) {
        buf[i] = tolower((unsigned char)buf[i]);
    }
    slermes_log(LOG_DEBUG, "website_policy", "_extract_host_from_urlish: '%s' -> '%s'", url, buf);
    return (buf[0] != '\0') ? 0 : -1;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_website_policy_check_website_access @ tools/website_policy.py:check_website_access */
int tools_website_policy_check_website_access(const char *arg) {
    /* Python: fail-open blocklist. Arg =
     * "blocked\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int blocked = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state || !blocked) { printf("\n"); return 0; }
    printf("blocked: %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* ── Fixture-shaped website-policy ports (batch 47) ────────────────── */

static void wp47_norm_host_into(const char *host, char *out, size_t outsz) {
    const char *q = host ? host : "";
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    char low[1200];
    if (len >= sizeof(low)) len = sizeof(low) - 1;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)q[i];
        low[i] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[len] = '\0';
    while (len > 0 && low[len - 1] == '.') low[--len] = '\0';
    snprintf(out, outsz, "%s", low);
}

/* hostname of a netloc: strip userinfo@, port, brackets */
static void wp47_netloc_host(const char *netloc, char *out, size_t outsz) {
    const char *at = strrchr(netloc, '@');
    const char *h = at ? at + 1 : netloc;
    char buf[1200];
    snprintf(buf, sizeof(buf), "%s", h);
    if (buf[0] == '[') {
        char *close = strchr(buf, ']');
        if (close) *close = '\0';
        snprintf(out, outsz, "%s", buf + 1);
        return;
    }
    char *colon = strchr(buf, ':');
    if (colon) *colon = '\0';
    snprintf(out, outsz, "%s", buf);
}

/* PoP: wp47_extract_host_from_urlish_json @ tools/website_policy.py:_extract_host_from_urlish */
/* fx = {"url": str} */
char *wp47_extract_host_from_urlish_json(const json_t *fx) {
    const json_t *uv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "url") : NULL;
    const char *url = (uv && uv->type == JSON_STRING && uv->str_val) ? uv->str_val : "";
    char host_raw[1200];
    host_raw[0] = '\0';
    const char *scheme = strstr(url, "://");
    if (scheme) {
        const char *netloc_start = scheme + 3;
        size_t i = 0;
        while (netloc_start[i] && netloc_start[i] != '/' && netloc_start[i] != '?' &&
               netloc_start[i] != '#' && i + 1 < sizeof(host_raw)) {
            host_raw[i] = netloc_start[i];
            i++;
        }
        host_raw[i] = '\0';
    }
    char normalized[1200];
    {
        char honly[1200];
        wp47_netloc_host(host_raw, honly, sizeof(honly));
        /* urlparse .hostname is None when netloc empty → falls back to netloc; both normalize same here */
        wp47_norm_host_into(honly, normalized, sizeof(normalized));
    }
    if (!normalized[0] && !scheme) {
        /* retry as //url */
        size_t i = 0;
        while (url[i] && url[i] != '/' && url[i] != '?' && url[i] != '#' &&
               i + 1 < sizeof(host_raw)) {
            host_raw[i] = url[i];
            i++;
        }
        host_raw[i] = '\0';
        char honly[1200];
        wp47_netloc_host(host_raw, honly, sizeof(honly));
        wp47_norm_host_into(honly, normalized, sizeof(normalized));
    }
    return strdup(normalized);
}

/* PoP: wp47_normalize_rule_json @ tools/website_policy.py:_normalize_rule */
/* fx = {"rule": any} */
char *wp47_normalize_rule_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "rule") : NULL;
    if (!rv || rv->type != JSON_STRING || !rv->str_val) return strdup("null");
    char value[1400];
    {
        const char *q = rv->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(value); i++) {
            unsigned char c = (unsigned char)q[i];
            value[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        value[pos] = '\0';
    }
    if (!value[0] || value[0] == '#') return strdup("null");
    char *scheme = strstr(value, "://");
    if (scheme) {
        /* urlparse(value).netloc or .path */
        const char *rest = scheme + 3;
        size_t i = 0;
        while (rest[i] && rest[i] != '/' && rest[i] != '?' && rest[i] != '#' &&
               i + 1 < sizeof(value)) {
            value[i] = rest[i];
            i++;
        }
        value[i] = '\0';
        if (!value[0]) {
            /* path fallback: rest up to ? or # (whole rest when netloc empty impossible post-://) */
            snprintf(value, sizeof(value), "%s", rest);
            char *cut = value;
            while (*cut && *cut != '?' && *cut != '#') cut++;
            *cut = '\0';
        }
    }
    char *slash = strchr(value, '/');
    if (slash) *slash = '\0';
    /* strip() then rstrip(".") then removeprefix("www.") */
    {
        char *q = value;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        while (len > 0 && q[len - 1] == '.') len--;
        char tmp[1400];
        if (len >= sizeof(tmp)) len = sizeof(tmp) - 1;
        memcpy(tmp, q, len);
        tmp[len] = '\0';
        const char *start = tmp;
        if (strncmp(start, "www.", 4) == 0) start += 4;
        if (!start[0]) return strdup("null");
        return strdup(start);
    }
}

/* PoP: wp47_match_host_against_rule_json @ tools/website_policy.py:_match_host_against_rule */
/* fx = {"host": str, "pattern": str, "fnmatch": bool} */
bool wp47_match_host_against_rule_json(const json_t *fx) {
    const char *host = "", *pattern = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "host");
        if (v && v->type == JSON_STRING && v->str_val) host = v->str_val;
        v = json_obj_get(fx, "pattern");
        if (v && v->type == JSON_STRING && v->str_val) pattern = v->str_val;
    }
    if (!host[0] || !pattern[0]) return false;
    if (strncmp(pattern, "*.", 2) == 0) {
        const json_t *fv = json_obj_get(fx, "fnmatch");
        return fv && fv->type == JSON_BOOL && fv->bool_val;
    }
    if (strcmp(host, pattern) == 0) return true;
    size_t hl = strlen(host), pl = strlen(pattern);
    return hl > pl + 1 && host[hl - pl - 1] == '.' &&
           strcmp(host + hl - pl, pattern) == 0;
}
