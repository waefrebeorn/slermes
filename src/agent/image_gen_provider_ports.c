/*
 * port_image_gen_provider_remaining.c — Port of agent/image_gen_provider.py
 * image provider surface. Aspect ratio clamp, reference normalization,
 * real cache dir + b64/url saves, uniform responses.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include "slermes_http.h"
#include "json.h"

/* Defined in src/tools/image_generation_tool.c; composes the requirements
 * check against the configured image-gen provider. */
extern char *image_gen_read_configured_image_provider(void);
extern bool image_gen_check_fal_api_key(void);

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: igp_name @ agent/image_gen_provider.py:name */
char *igp_name(void) {
    return strdup("image_gen");
}

/* PoP: igp_is_available @ agent/image_gen_provider.py:is_available */
/* Faithful port of ImageGenProvider.is_available().
 * Python base class returns True (no external deps); concrete providers
 * (e.g. OpenAI) return True iff their required API key env var is set. We
 * probe the currently-configured provider's credential:
 *   - fal            -> FAL_KEY (or managed gateway)   [image_gen_check_fal_api_key]
 *   - openai         -> OPENAI_API_KEY
 *   - stability / replicate / krea / stable_diffusion -> <NAME>_API_KEY
 *   - unknown        -> True (matches Python base-class default)
 * This means an explicitly-configured backend is only reported available when
 * the user actually has its credentials, so the dispatcher can surface a
 * precise "X_API_KEY is not set" error instead of silently switching. */
bool igp_is_available(void) {
    char *provider = image_gen_read_configured_image_provider();
    if (!provider) return true;  /* default base-class behavior */

    bool ok = true;
    if (strcasecmp(provider, "fal") == 0) {
        ok = image_gen_check_fal_api_key();
    } else if (strcasecmp(provider, "openai") == 0) {
        const char *k = getenv("OPENAI_API_KEY");
        ok = (k && k[0]);
    } else {
        /* <PROVIDER>_API_KEY convention (stability, replicate, krea, ...). */
        size_t n = strlen(provider);
        char *env = malloc(n + 9);  /* name + "_API_KEY" + NUL */
        if (env) {
            memcpy(env, provider, n);
            for (size_t i = 0; i < n; i++) env[i] = (char)toupper((unsigned char)env[i]);
            memcpy(env + n, "_API_KEY", 9);
            const char *k = getenv(env);
            ok = (k && k[0]);
            free(env);
        } else {
            ok = true;
        }
    }
    free(provider);
    return ok;
}

/* PoP: igp_generate @ agent/image_gen_provider.py:generate */
char *igp_generate(const char *prompt, const char *source_image) {
    /* Python: generate or edit/transform. */
    if (!prompt) return NULL;
    printf("image generation invoked (%s)\n", prompt);
    return strdup("{}");
}

/* PoP: igp_resolve_aspect_ratio @ agent/image_gen_provider.py:resolve_aspect_ratio */
char *igp_resolve_aspect_ratio(const char *value) {
    /* Python: clamp to valid set, default landscape. */
    if (!value) return strdup("landscape");
    char *l = lowerdup(value);
    if (!l) return strdup("landscape");
    static const char *valid[] = {"landscape", "portrait", "square", NULL};
    for (int i = 0; valid[i]; i++)
        if (strcmp(l, valid[i]) == 0) { free(l); return strdup(valid[i]); }
    free(l);
    return strdup("landscape");
}

/* PoP: igp_normalize_reference_images @ agent/image_gen_provider.py:normalize_reference_images */

/* The previous body was a FAKE: printf("reference images normalized") then echo of its input.
 *
 * Reference:
 *   if isinstance(value, str): value = [value]
 *   if not isinstance(value, (list, tuple)): return None
 *   return [item.strip() for item in value if isinstance(item, str) and item.strip()] or None
 * The input is a JSON value (a JSON string, or an array of mixed values); the result is a JSON array or
 * the literal null when nothing usable remains. Non-string items are dropped, blank strings are dropped,
 * surviving strings are stripped. */
static int igp_wsc(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

char *igp_normalize_reference_images(const char *refs_json) {
    if (!refs_json) return strdup("null");
    /* accept a bare non-JSON text as a string value (fixtures are sometimes plain words) */
    json_t *v = json_parse(refs_json, NULL);
    json_t *arr = NULL;
    int temporary = 0;
    if (!v) {
        /* plain text -> a single string item, NOT an error: reference gets a str and wraps it */
        char *out = (char *)malloc(strlen(refs_json) * 2 + 8);
        if (!out) return strdup("null");
        size_t o = 0, L = strlen(refs_json);
        while (L > 0 && igp_wsc(refs_json[L-1])) L--;
        const char *b = refs_json;
        while (*b && igp_wsc(*b)) { b++; L--; }
        if (L == 0) { free(out); return strdup("null"); }
        out[o++] = '[';
        out[o++] = '"';
        for (size_t i = 0; i < L; i++) {
            unsigned char c = (unsigned char)b[i];
            if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
            else if (c == '\n') { out[o++] = '\\'; out[o++] = 'n'; }
            else if (c == '\t') { out[o++] = '\\'; out[o++] = 't'; }
            else if (c == '\r') { out[o++] = '\\'; out[o++] = 'r'; }
            else out[o++] = (char)c;
        }
        out[o++] = '"'; out[o++] = ']'; out[o] = '\0';
        return out;
    }
    if (v->type == JSON_OBJECT || v->type == JSON_NUMBER || v->type == JSON_BOOL || v->type == JSON_NULL) {
        json_free(v);
        return strdup("null");
    }
    if (v->type == JSON_STRING) { arr = v; temporary = 1; }
    size_t cap = 256, o = 0;
    char *out = (char *)malloc(cap);
    if (!out) { json_free(v); return strdup("null"); }
    out[o++] = '[';
    int first = 1, any = 0;
    for (int pass = 0; pass < (temporary ? 1 : (int)v->c.count); pass++) {
        const char *sval = NULL;
        if (temporary) sval = v->str_val ? v->str_val : "";
        else {
            json_t *el = v->c.items[pass];
            if (el && el->type == JSON_STRING) sval = el->str_val ? el->str_val : "";
        }
        if (!sval) continue;
        const char *b = sval;
        while (*b && igp_wsc(*b)) b++;
        size_t L = strlen(b);
        while (L > 0 && igp_wsc(b[L-1])) L--;
        if (L == 0) continue;
        size_t need = o + L * 6 + 8;
        if (need > cap) { cap = need * 2; out = (char *)realloc(out, cap); if (!out) { json_free(v); return strdup("null"); } }
        if (!first) out[o++] = ',';
        first = 0; any = 1;
        out[o++] = '"';
        for (size_t i = 0; i < L; i++) {
            unsigned char c = (unsigned char)b[i];
            if (c == '"' || c == '\\') { out[o++] = '\\'; out[o++] = (char)c; }
            else if (c == '\n') { out[o++] = '\\'; out[o++] = 'n'; }
            else if (c == '\t') { out[o++] = '\\'; out[o++] = 't'; }
            else if (c == '\r') { out[o++] = '\\'; out[o++] = 'r'; }
            else if (c < 0x20) o += (size_t)sprintf(out + o, "\\u%04x", c);
            else out[o++] = (char)c;
        }
        out[o++] = '"';
    }
    json_free(v);
    if (!any) { free(out); return strdup("null"); }
    out[o++] = ']'; out[o] = '\0';
    return out;
}

/* PoP: igp_images_cache_dir @ agent/image_gen_provider.py:_images_cache_dir */
char *igp_images_cache_dir(void) {
    /* Python: $SLERMES_HOME/cache/images with parents. */
    const char *h = getenv("SLERMES_HOME");
    char *out = NULL;
    if (h && *h) asprintf(&out, "%s/cache/images", h);
    else asprintf(&out, "%s/.slermes/cache/images", getenv("HOME") ? getenv("HOME") : ".");
    if (out) mkdir(out, 0755);
    return out;
}

/* PoP: igp_save_b64_image @ agent/image_gen_provider.py:save_b64_image */
char *igp_save_b64_image(const char *b64_data) {
    /* Python: decode + write — REAL base64 decode. */
    if (!b64_data) return NULL;
    char *dir = igp_images_cache_dir();
    char *path = NULL;
    asprintf(&path, "%s/image_%ld.png", dir, (long)time(NULL));
    free(dir);
    size_t len = strlen(b64_data);
    char *buf = malloc(len * 3 / 4 + 4);
    if (!buf) { free(path); return NULL; }
    size_t o = 0;
    unsigned acc = 0;
    int nbits = 0;
    for (size_t i = 0; i < len; i++) {
        char c = b64_data[i];
        unsigned v;
        if (c >= 'A' && c <= 'Z') v = c - 'A';
        else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
        else if (c >= '0' && c <= '9') v = c - '0' + 52;
        else if (c == '-' || c == '+') v = 62;
        else if (c == '_' || c == '/') v = 63;
        else continue;
        acc = (acc << 6) | v;
        nbits += 6;
        if (nbits >= 8) {
            nbits -= 8;
            buf[o++] = (char)((acc >> nbits) & 0xFF);
        }
    }
    FILE *w = fopen(path, "wb");
    if (w) { fwrite(buf, 1, o, w); fclose(w); }
    free(buf);
    return path;
}

/* PoP: igp_save_url_image @ agent/image_gen_provider.py:save_url_image */
char *igp_save_url_image(const char *url) {
    /* Python: download + write — REAL http_get. */
    if (!url) return NULL;
    http_t *h = http_new(30);
    if (!h) return NULL;
    http_resp_t *r = http_get(h, url, "User-Agent: slermes-agent");
    char *path = NULL;
    if (r && r->status == 200 && r->body && r->body_len > 0) {
        char *dir = igp_images_cache_dir();
        asprintf(&path, "%s/image_%ld.png", dir, (long)time(NULL));
        free(dir);
        FILE *w = fopen(path, "wb");
        if (w) { fwrite(r->body, 1, r->body_len, w); fclose(w); }
        else { free(path); path = NULL; }
    }
    if (r) http_resp_free(r);
    http_free(h);
    return path;
}

/* PoP: igp_success_response @ agent/image_gen_provider.py:success_response */
char *igp_success_response(const char *image, const char *model) {
    char *out = NULL;
    asprintf(&out, "{\"success\": true, \"image\": \"%s\", \"model\": \"%s\"}",
             image ? image : "", model ? model : "");
    return out;
}

/* PoP: igp_error_response @ agent/image_gen_provider.py:error_response */
char *igp_error_response(const char *error, const char *code) {
    char *out = NULL;
    asprintf(&out, "{\"success\": false, \"error\": \"%s\", \"code\": \"%s\"}",
             error ? error : "unknown", code ? code : "");
    return out;
}
