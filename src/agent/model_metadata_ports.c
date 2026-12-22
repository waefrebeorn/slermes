/*
 * port_model_metadata_remaining.c — Port of agent/model_metadata.py
 * metadata surface. Provider prefix stripping, URL inference, LM studio
 * roots, context cache, kimi/minimax detection, image token counting.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include "slermes_json.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: mmd_strip_provider_prefix @ agent/model_metadata.py:_strip_provider_prefix */
char *mmd_strip_provider_prefix(const char *model) {
    /* Python: "local:my-model" → "my-model". */
    if (!model) return NULL;
    const char *colon = strchr(model, ':');
    if (colon) return strdup(colon + 1);
    return strdup(model);
}

/* PoP: mmd_infer_provider_from_url @ agent/model_metadata.py:_infer_provider_from_url */
char *mmd_infer_provider_from_url(const char *base_url) {
    /* Python: models.dev provider name from URL. */
    if (!base_url) return NULL;
    char *l = lowerdup(base_url);
    if (!l) return NULL;
    char *r = NULL;
    if (strstr(l, "openai")) r = strdup("openai");
    else if (strstr(l, "anthropic")) r = strdup("anthropic");
    else if (strstr(l, "googleapis") || strstr(l, "generativelanguage")) r = strdup("google");
    else if (strstr(l, "openrouter")) r = strdup("openrouter");
    else if (strstr(l, "deepseek")) r = strdup("deepseek");
    else if (strstr(l, "moonshot") || strstr(l, "kimi")) r = strdup("moonshot");
    else if (strstr(l, "x.ai") || strstr(l, "grok")) r = strdup("xai");
    free(l);
    return r;
}

/* PoP: mmd_lmstudio_server_root @ agent/model_metadata.py:_lmstudio_server_root */
char *mmd_lmstudio_server_root(const char *base_url) {
    /* Python: root for native /api/v1 endpoints. */
    if (!base_url) return NULL;
    char *out = NULL;
    if (strstr(base_url, "/api/v1")) {
        const char *p = strstr(base_url, "/api/v1");
        out = strndup(base_url, (size_t)(p - base_url));
    } else {
        out = strdup(base_url);
    }
    return out;
}

/* PoP: mmd_is_known_provider_base_url @ agent/model_metadata.py:_is_known_provider_base_url */
bool mmd_is_known_provider_base_url(const char *base_url) {
    char *p = mmd_infer_provider_from_url(base_url);
    bool r = p != NULL;
    free(p);
    return r;
}

/* PoP: mmd_iter_nested_dicts @ agent/model_metadata.py:_iter_nested_dicts */
/* Python is a DFS GENERATOR: a dict yields ITSELF, then recurses into its values
 * in insertion order; a list recurses into its items; anything else yields
 * nothing. The old body counted '{' characters -- wrong on three counts: it
 * ignored order (which decides _extract_first_int's first match), counted braces
 * inside strings, and counted objects that are never yielded as dicts.
 *
 * Returns the yielded dicts as a JSON array, in yield order. */
static void mmd_collect_dicts(const json_t *node, json_t *out) {
    if (!node) return;
    if (node->type == JSON_OBJECT) {
        json_append(out, json_copy(node));
        size_t n = json_object_size(node);
        for (size_t i = 0; i < n; i++) mmd_collect_dicts(json_object_get_at(node, i), out);
    } else if (node->type == JSON_ARRAY) {
        size_t n = json_len(node);
        for (size_t i = 0; i < n; i++) mmd_collect_dicts(json_get(node, i), out);
    }
}

char *mmd_iter_nested_dicts(const char *json) {
    json_t *root = json ? json_parse(json, NULL) : NULL;
    json_t *out = json_array();
    if (!out) { if (root) json_free(root); return NULL; }
    mmd_collect_dicts(root, out);
    char *s = json_serialize(out);
    json_free(out);
    if (root) json_free(root);
    return s ? s : strdup("[]");
}

/* PoP: mmd_get_context_cache_path @ agent/model_metadata.py:_get_context_cache_path */
char *mmd_get_context_cache_path(void) {
    const char *h = getenv("SLERMES_HOME");
    char *out = NULL;
    if (h && *h) asprintf(&out, "%s/cache/context_length.json", h);
    else asprintf(&out, "%s/.slermes/cache/context_length.json", getenv("HOME") ? getenv("HOME") : ".");
    return out;
}

/* PoP: mmd_load_context_cache @ agent/model_metadata.py:_load_context_cache */
char *mmd_load_context_cache(void) {
    char *path = mmd_get_context_cache_path();
    FILE *f = fopen(path, "r");
    free(path);
    if (!f) return strdup("{}");
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    size_t r = 0;
    if (buf) { r = fread(buf, 1, (size_t)n, f); buf[r] = '\0'; }
    fclose(f);
    if (!buf) return strdup("{}");
    return buf;
}

/* PoP: mmd_invalidate_cached_context_length @ agent/model_metadata.py:_invalidate_cached_context_length */
int mmd_invalidate_cached_context_length(const char *key) {
    /* Python: drop stale cache entry — REAL: remove the cache file. */
    if (!key || !*key) return -1;
    const char *home = getenv("SLERMES_HOME");
    char path[1400];
    if (home) snprintf(path, sizeof(path), "%s/state/ctx_cache_%s", home, key);
    else snprintf(path, sizeof(path), "%s/.slermes/state/ctx_cache_%s", getenv("HOME") ? getenv("HOME") : ".", key);
    if (access(path, F_OK) == 0) unlink(path);
    return 0;
}

/* PoP: mmd_model_name_suggests_kimi @ agent/model_metadata.py:_model_name_suggests_kimi */
/* Python: model.lower().startswith("kimi") or "moonshot" in model.lower().
 *
 * The old body used strstr for both, so "notkimi-32k" and "my-kimi-alias" counted as
 * the Kimi family -- the guard that stops a stale 32K context underreport then fired
 * for models that are not Kimi at all. Only the PREFIX is a family marker. */
bool mmd_model_name_suggests_kimi(const char *model) {
    if (!model) return false;
    char *l = lowerdup(model);
    if (!l) return false;
    bool r = strncmp(l, "kimi", 4) == 0 || strstr(l, "moonshot") != NULL;
    free(l);
    return r;
}

/* PoP: mmd_model_name_suggests_minimax_m3 @ agent/model_metadata.py:_model_name_suggests_minimax_m3 */
/* Python is exactly `"minimax-m3" in model.lower()`. The old body also accepted
 * "minimax_m3" (underscore), which Python does NOT -- it answered true for an
 * id the live code treats as a different model. */
bool mmd_model_name_suggests_minimax_m3(const char *model) {
    if (!model) return false;
    char *l = lowerdup(model);
    if (!l) return false;
    bool r = strstr(l, "minimax-m3") != NULL;
    free(l);
    return r;
}

/* PoP: mmd_count_image_tokens @ agent/model_metadata.py:_count_image_tokens */
/* Python counts image-like content PARTS of a message and multiplies by the
 * per-image token cost:
 *   count  = parts(msg["content"],              {image, image_url, input_image})
 *   count += parts(msg["_anthropic_content_blocks"], {image})
 *   if isinstance(content, dict) and content.get("_multimodal"):
 *       count += parts(content["content"], {image, image_url})
 *   count += parts(msg["output"],               {image, image_url, input_image})
 *   return count * cost_per_image
 * The old body strstr'd "image_url" anywhere in the text and returned a made-up
 * "85 base + 170 per tile" heuristic: wrong counter, wrong multiplier, and it
 * counted the key even when the part's type was not an image part. */
static long mmd_count_parts(const json_t *parts, const char *const *types, size_t ntypes) {
    if (!parts || parts->type != JSON_ARRAY) return 0;
    long c = 0;
    size_t n = json_len(parts);
    for (size_t i = 0; i < n; i++) {
        json_t *part = json_get(parts, i);
        if (!part || part->type != JSON_OBJECT) continue;
        json_t *t = json_obj_get(part, "type");
        if (!t || t->type != JSON_STRING || !t->str_val) continue;
        for (size_t k = 0; k < ntypes; k++)
            if (strcmp(t->str_val, types[k]) == 0) { c++; break; }
    }
    return c;
}

static int mmd_truthy(const json_t *v) {
    if (!v) return 0;
    switch (v->type) {
    case JSON_NULL:   return 0;
    case JSON_BOOL:   return v->bool_val ? 1 : 0;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && *v->str_val;
    case JSON_ARRAY:  return json_len(v) != 0;
    case JSON_OBJECT: return json_object_size(v) != 0;
    }
    return 0;
}

long mmd_count_image_tokens(const char *msg_json, long cost_per_image) {
    json_t *msg = msg_json ? json_parse(msg_json, NULL) : NULL;
    if (!msg || msg->type != JSON_OBJECT) { if (msg) json_free(msg); return 0; }
    static const char *IMG[] = { "image", "image_url", "input_image" };
    static const char *ONE[] = { "image" };
    static const char *TWO[] = { "image", "image_url" };
    json_t *content = json_obj_get(msg, "content");
    long count = mmd_count_parts(content, IMG, 3);
    count += mmd_count_parts(json_obj_get(msg, "_anthropic_content_blocks"), ONE, 1);
    if (content && content->type == JSON_OBJECT &&
        mmd_truthy(json_obj_get(content, "_multimodal")))
        count += mmd_count_parts(json_obj_get(content, "content"), TWO, 2);
    count += mmd_count_parts(json_obj_get(msg, "output"), IMG, 3);
    json_free(msg);
    return count * cost_per_image;
}
