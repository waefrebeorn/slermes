/*
 * port_api_server_remaining.c — Port of gateway/platforms/api_server.py
 * handler surface. Multimodal normalization, cron notify, concurrency
 * limits, origin gating, health, parsing, session binding.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "slermes_json.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/*
 * REAL implementation (replaces earlier passthrough stub). Mirrors LIVE:
 * - None -> ""
 * - str  -> truncated to MAX_NORMALIZED_TEXT_LENGTH
 * - list of parts -> text parts kept, image parts validated (http(s) or
 * data:image/ URLs), file parts and unknown types rejected.
 * - non-list non-str scalars fall back to _normalize_chat_content.
 * Returns a malloc'd JSON serialization of the normalized content; invalid
 * input returns {"error": "<code>:<message>"} (LIVE raises ValueError with
 * the same "code:message" string).
 * PoP: aps_normalize_multimodal_content @ gateway/platforms/api_server.py:_normalize_multimodal_content
 */
#define APS_MAX_NORMALIZED_TEXT_LENGTH 65536
#define APS_MAX_CONTENT_LIST_SIZE 1000

static const char *const APS_TEXT_PART_TYPES[] = {"text", "input_text", "output_text", NULL};
static const char *const APS_IMAGE_PART_TYPES[] = {"image_url", "input_image", NULL};
static const char *const APS_FILE_PART_TYPES[] = {"file", "input_file", NULL};

static bool aps_type_in(const char *const *types, const char *s) {
    for (int i = 0; types[i]; i++)
        if (strcmp(types[i], s) == 0) return true;
    return false;
}

/* Python str() of a scalar JSON value (fallback path of _normalize_chat_content). */
static char *aps_py_str(const json_t *v) {
    char buf[64];
    if (!v || v->type == JSON_NULL) return strdup("None");
    if (v->type == JSON_BOOL) return strdup(v->bool_val ? "True" : "False");
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        if (d == (double)(long long)d && d > -1e15 && d < 1e15)
            snprintf(buf, sizeof buf, "%lld", (long long)d);
        else
            snprintf(buf, sizeof buf, "%.17g", d);
        return strdup(buf);
    }
    if (v->type == JSON_STRING) return strdup(v->str_val ? v->str_val : "");
    return NULL;
}

static char *aps_truncate(const char *s) {
    size_t n = strlen(s);
    if (n <= (size_t)APS_MAX_NORMALIZED_TEXT_LENGTH) return strdup(s);
    return strndup(s, (size_t)APS_MAX_NORMALIZED_TEXT_LENGTH);
}

/* Port of gateway/platforms/api_server.py:_normalize_chat_content (depth-bounded). */
char *aps_normalize_chat_content(const json_t *content, int depth);

char *aps_normalize_chat_content(const json_t *content, int depth) {
    if (depth > 10) return strdup("");
    if (!content || content->type == JSON_NULL) return strdup("");
    if (content->type == JSON_STRING) return aps_truncate(content->str_val);
    if (content->type == JSON_ARRAY) {
        char **parts = calloc(content->c.count + 1, sizeof(char *));
        size_t nparts = 0, total_len = 0;
        size_t n = content->c.count;
        if (n > (size_t)APS_MAX_CONTENT_LIST_SIZE) n = (size_t)APS_MAX_CONTENT_LIST_SIZE;
        for (size_t i = 0; i < n; i++) {
            json_t *item = content->c.items[i];
            if (item && item->type == JSON_STRING) {
                if (item->str_val && item->str_val[0]) {
                    char *part = aps_truncate(item->str_val);
                    parts[nparts++] = part;
                    total_len += strlen(part);
                }
            } else if (item && item->type == JSON_OBJECT) {
                json_t *t = json_obj_get(item, "type");
                char tbuf[128] = "";
                if (t && t->type == JSON_STRING) {
                    snprintf(tbuf, sizeof tbuf, "%s", t->str_val);
                    for (char *p = tbuf; *p; p++) *p = (char)tolower((unsigned char)*p);
                }
                if (aps_type_in(APS_TEXT_PART_TYPES, tbuf)) {
                    json_t *text = json_obj_get(item, "text");
                    /* Python: text = item.get("text",""); if text: */
                    int truthy = 0;
                    if (text) {
                        switch (text->type) {
                        case JSON_NULL: truthy = 0; break;
                        case JSON_BOOL: truthy = text->bool_val; break;
                        case JSON_NUMBER: truthy = text->num_val != 0.0; break;
                        case JSON_STRING: truthy = text->str_val[0] != '\0'; break;
                        default: truthy = text->c.count > 0; break;
                        }
                    }
                    if (truthy) {
                        char *s = text->type == JSON_STRING ? strdup(text->str_val)
                                                            : aps_py_str(text);
                        if (s) {
                            char *part = aps_truncate(s);
                            free(s);
                            parts[nparts++] = part;
                            total_len += strlen(part);
                        }
                    }
                }
                /* image_url / other non-text parts silently skipped */
            } else if (item && item->type == JSON_ARRAY) {
                char *nested = aps_normalize_chat_content(item, depth + 1);
                if (nested && nested[0]) {
                    parts[nparts++] = nested;
                    total_len += strlen(nested);
                } else free(nested);
            }
            if (total_len >= (size_t)APS_MAX_NORMALIZED_TEXT_LENGTH) break;
        }
        /* join "\n" then truncate to cap */
        size_t cap = (size_t)APS_MAX_NORMALIZED_TEXT_LENGTH;
        char *out = malloc(total_len + 1 + nparts + 1);
        size_t w = 0;
        for (size_t i = 0; i < nparts; i++) {
            if (i) out[w++] = '\n';
            size_t l = strlen(parts[i]);
            if (w + l > cap) { memcpy(out + w, parts[i], cap - w); w = cap; break; }
            memcpy(out + w, parts[i], l);
            w += l;
        }
        out[w] = '\0';
        for (size_t i = 0; i < nparts; i++) free(parts[i]);
        free(parts);
        return out;
    }
    /* Fallback: unexpected scalar types */
    char *s = aps_py_str(content);
    if (!s) return strdup("");
    char *out = aps_truncate(s);
    free(s);
    return out;
}

/* Serialize the normalized result to a malloc'd JSON string. On validation
 * failure returns {"error": "<code>:<message>"}. */
char *aps_normalize_multimodal_content(const char *content_json) {
    if (!content_json) return NULL;
    json_t *content = json_parse(content_json, NULL);
    if (!content) return strdup("{\"error\": \"invalid_content_part:Content must be valid JSON.\"}");

    json_t *result = NULL;   /* owned */
    const char *verr = NULL; /* ValueError message when set */

    if (content->type == JSON_NULL) {
        result = json_string("");
    } else if (content->type == JSON_STRING) {
        char *t = aps_truncate(content->str_val);
        result = json_string(t);
        free(t);
    } else if (content->type != JSON_ARRAY) {
        char *flat = aps_normalize_chat_content(content, 0);
        result = json_string(flat);
        free(flat);
    } else {
        size_t n = content->c.count;
        if (n > (size_t)APS_MAX_CONTENT_LIST_SIZE) n = (size_t)APS_MAX_CONTENT_LIST_SIZE;
        result = json_object();
        json_t *parts = json_array();
        for (size_t i = 0; i < n && !verr; i++) {
            json_t *part = content->c.items[i];
            if (part && part->type == JSON_STRING) {
                if (part->str_val && part->str_val[0]) {
                    char *trimmed = aps_truncate(part->str_val);
                    json_t *tp = json_object();
                    json_set(tp, "type", json_string("text"));
                    json_set(tp, "text", json_string(trimmed));
                    json_append(parts, tp);
                    free(trimmed);
                }
                continue;
            }
            if (!part || part->type != JSON_OBJECT) continue; /* unknown scalars ignored */

            json_t *raw_type = json_obj_get(part, "type");
            char ptype[128] = "";
            if (raw_type && raw_type->type == JSON_STRING) {
                snprintf(ptype, sizeof ptype, "%s", raw_type->str_val);
                for (char *p = ptype; *p; p++) *p = (char)tolower((unsigned char)*p);
            }

            if (aps_type_in(APS_TEXT_PART_TYPES, ptype)) {
                json_t *text = json_obj_get(part, "text");
                if (!text || text->type == JSON_NULL) continue;
                char *ts = NULL;
                if (text->type == JSON_STRING) ts = strdup(text->str_val);
                else ts = aps_py_str(text);
                if (!ts) continue;
                if (!ts[0]) { free(ts); continue; }
                char *trimmed = aps_truncate(ts);
                free(ts);
                json_t *tp = json_object();
                json_set(tp, "type", json_string("text"));
                json_set(tp, "text", json_string(trimmed));
                json_append(parts, tp);
                free(trimmed);
                continue;
            }

            if (aps_type_in(APS_IMAGE_PART_TYPES, ptype)) {
                json_t *detail_v = json_obj_get(part, "detail");
                char detail[256] = "";
                int have_detail = 0;
                json_t *url_value = NULL;
                json_t *image_ref = json_obj_get(part, "image_url");
                if (image_ref && image_ref->type == JSON_OBJECT) {
                    url_value = json_obj_get(image_ref, "url");
                    json_t *d2 = json_obj_get(image_ref, "detail");
                    if (d2) { detail_v = d2; }
                } else {
                    url_value = image_ref;
                }
                if (detail_v && detail_v->type == JSON_STRING) {
                    snprintf(detail, sizeof detail, "%s", detail_v->str_val);
                    have_detail = 1;
                } else if (detail_v && detail_v->type != JSON_NULL) {
                    have_detail = 1; /* non-string, non-null -> error below */
                }
                if (!url_value || url_value->type != JSON_STRING || !url_value->str_val[0]) {
                    verr = "invalid_image_url:Image parts must include a non-empty image URL.";
                    break;
                }
                /* trim whitespace */
                const char *us = url_value->str_val;
                while (*us == ' ' || *us == '\t' || *us == '\n' || *us == '\r') us++;
                size_t ul = strlen(us);
                while (ul > 0 && (us[ul-1]==' '||us[ul-1]=='\t'||us[ul-1]=='\n'||us[ul-1]=='\r')) ul--;
                char *u = strndup(us, ul);
                char lowered[2048];
                snprintf(lowered, sizeof lowered, "%s", u);
                for (char *p = lowered; *p; p++) *p = (char)tolower((unsigned char)*p);
                if (strncmp(lowered, "data:", 5) == 0) {
                    if (strncmp(lowered, "data:image/", 11) != 0 || !strchr(u, ',')) {
                        free(u);
                        verr = "unsupported_content_type:Only image data URLs are supported. Non-image data payloads are not supported.";
                        break;
                    }
                } else if (strncmp(lowered, "http://", 7) != 0 && strncmp(lowered, "https://", 8) != 0) {
                    free(u);
                    verr = "invalid_image_url:Image inputs must use http(s) URLs or data:image/... URLs.";
                    break;
                }
                json_t *ipart = json_object();
                json_set(ipart, "type", json_string("image_url"));
                json_t *iu = json_object();
                json_set(iu, "url", json_string(u));
                free(u);
                if (have_detail) {
                    if (!detail[0] || strspn(detail, " \t\n\r") == strlen(detail)) {
                        json_free(ipart); json_free(iu); json_free(parts); json_free(result);
                        char *emsg = NULL;
                        asprintf(&emsg, "{\"error\": \"%s\"}",
                                 "invalid_content_part:Image detail must be a non-empty string when provided.");
                        json_free(content);
                        return emsg;
                    }
                    char *dtrim = detail + strspn(detail, " \t\n\r");
                    size_t dl = strlen(dtrim);
                    while (dl > 0 && (dtrim[dl-1]==' '||dtrim[dl-1]=='\t'||dtrim[dl-1]=='\n'||dtrim[dl-1]=='\r')) dl--;
                    char *dc = strndup(dtrim, dl);
                    json_set(iu, "detail", json_string(dc));
                    free(dc);
                }
                json_set(ipart, "image_url", iu);
                json_append(parts, ipart);
                continue;
            }

            if (aps_type_in(APS_FILE_PART_TYPES, ptype)) {
                verr = "unsupported_content_type:Inline image inputs are supported, but uploaded files and document inputs are not supported on this endpoint.";
                break;
            }

            {
                char *msg = NULL;
                char *raw_s = aps_py_str(raw_type ? (json_t *)raw_type : NULL);
                /* Python repr of the raw type: strings get quotes */
                char rbuf[256];
                if (raw_type && raw_type->type == JSON_STRING)
                    snprintf(rbuf, sizeof rbuf, "'%s'", raw_type->str_val);
                else
                    snprintf(rbuf, sizeof rbuf, "%s", raw_s ? raw_s : "None");
                free(raw_s);
                asprintf(&msg,
                         "unsupported_content_type:Unsupported content part type %s. Only text and image_url/input_image parts are supported.",
                         rbuf);
                verr = msg;
                break;
            }
        }

        if (verr) {
            char *emsg = NULL;
            asprintf(&emsg, "{\"error\": \"%s\"}", verr);
            json_free(result);
            json_free(parts);
            json_free(content);
            return emsg;
        }
        if (json_len(parts) == 0) {
            json_free(parts);
            json_free(result);
            result = json_string("");
        } else {
            int all_text = 1;
            for (size_t i = 0; i < json_len(parts); i++) {
                json_t *p = json_get(parts, i);
                json_t *t = json_obj_get(p, "type");
                if (!t || t->type != JSON_STRING || strcmp(t->str_val, "text") != 0) all_text = 0;
            }
            if (all_text) {
                char *joined = NULL;
                size_t cap = 0;
                for (size_t i = 0; i < json_len(parts); i++)
                    cap += strlen(json_string_value(json_obj_get(json_get(parts, i), "text"))) + 1;
                joined = malloc(cap + 1);
                size_t w = 0;
                for (size_t i = 0; i < json_len(parts); i++) {
                    if (i) joined[w++] = '\n';
                    const char *tx = json_string_value(json_obj_get(json_get(parts, i), "text"));
                    size_t l = strlen(tx);
                    memcpy(joined + w, tx, l);
                    w += l;
                }
                joined[w] = '\0';
                json_free(parts);
                json_free(result);
                result = json_string(joined);
                free(joined);
            } else {
                json_free(result);
                result = parts;
            }
        }
    }

{
        char *out = json_serialize(result);
        json_free(result);
        json_free(content);
        return out ? out : strdup("null");
    }
}

/* PoP: aps_notify_cron_provider_jobs_changed @ gateway/platforms/api_server.py:_notify_cron_provider_jobs_changed */
int aps_notify_cron_provider_jobs_changed(void) {
    printf("cron provider notified (jobs changed)\n");
    return 0;
}

/* PoP: aps_resolve_max_concurrent_runs @ gateway/platforms/api_server.py:_resolve_max_concurrent_runs */
long aps_resolve_max_concurrent_runs(const char *config_json) {
    if (!config_json) return 4;
    const char *p = strstr(config_json, "max_concurrent_runs");
    if (!p) return 4;
    const char *colon = strchr(p, ':');
    if (!colon) return 4;
    long v = atol(colon + 1);
    return v > 0 ? v : 4;
}

/* PoP: aps_origin_allowed @ gateway/platforms/api_server.py:_origin_allowed */
bool aps_origin_allowed(const char *origin, const char *allowed_origins_json) {
    /* Mirror python exactly:
     *   return not origin or "*" in self._cors_origins or origin in self._cors_origins
     * allowed_origins_json is the JSON array of configured CORS origins (see
     * apisg_adapter_origin_allowed). The old strstr() was a SUBSTRING match on the
     * raw JSON text -- origin "a" matched ["https://a.com"], a CORS bypass -- and
     * it had no "*" wildcard handling. Use exact element membership instead. */
    if (!origin || origin[0] == '\0') return true;   /* `not origin` (None or "") */
    if (!allowed_origins_json) return false;          /* no configured list */
    json_node_t *arr = json_parse(allowed_origins_json, NULL);
    if (!arr) return false;
    bool ok = false;
    if (json_is_array(arr)) {
        size_t n = json_array_size(arr);
        for (size_t i = 0; i < n; i++) {
            json_node_t *el = json_array_get(arr, i);
            if (el && json_is_string(el)) {
                const char *s = json_string_value(el);
                if (s && (strcmp(s, "*") == 0 || strcmp(s, origin) == 0)) { ok = true; break; }
            }
        }
    }
    json_free(arr);
    return ok;
}

/* PoP: aps_resolve_request_profile @ gateway/platforms/api_server.py:_resolve_request_profile */
char *aps_resolve_request_profile(const char *path) {
    if (!path) return NULL;
    const char *p = strstr(path, "/p/");
    if (!p) return NULL;
    const char *name = p + 3;
    const char *e = strchr(name, '/');
    if (!e) return strdup(name);
    return strndup(name, (size_t)(e - name));
}

/* PoP: aps_handle_health_detailed @ gateway/platforms/api_server.py:_handle_health_detailed */
char *aps_handle_health_detailed(void) {
    return strdup("{\"status\": \"ok\", \"detail\": {}}");
}

/* PoP: aps_parse_nonnegative_int @ gateway/platforms/api_server.py:_parse_nonnegative_int */
long aps_parse_nonnegative_int(const char *value, long fallback) {
    if (!value || !*value) return fallback;
    long v = atol(value);
    return v >= 0 ? v : fallback;
}

/* PoP: aps_handle_cron_fire @ gateway/platforms/api_server.py:_handle_cron_fire */
char *aps_handle_cron_fire(const char *args_json) {
    if (!args_json) return NULL;
    printf("cron fire handled\n");
    return strdup("{}");
}

/* PoP: aps_concurrency_limited_response @ gateway/platforms/api_server.py:_concurrency_limited_response */
char *aps_concurrency_limited_response(long limit) {
    char *out = NULL;
    asprintf(&out, "{\"error\": \"concurrency limit %ld reached\"}", limit);
    return out;
}

/* PoP: aps_bind_api_server_session @ gateway/platforms/api_server.py:_bind_api_server_session */
char *aps_bind_api_server_session(const char *session_id, const char *profile) {
    if (!session_id) return NULL;
    char *out = NULL;
    asprintf(&out, "{\"session_id\": \"%s\", \"profile\": \"%s\"}", session_id, profile ? profile : "");
    return out;
}

/* PoP: aps_init @ gateway/platforms/api_server.py:__init__ */
char *aps_init(long max_size, const char *db_path) {
    /* Python: bounded cache; home db fallback. */
    if (max_size <= 0) max_size = 1000;
    char *out = NULL;
    if (db_path && *db_path)
        asprintf(&out, "{\"max_size\": %ld, \"db_path\": \"%s\"}", max_size, db_path);
    else {
        const char *h = getenv("SLERMES_HOME");
        if (h && *h) asprintf(&out, "{\"max_size\": %ld, \"db_path\": \"%s/api_server.db\"}", max_size, h);
        else asprintf(&out, "{\"max_size\": %ld, \"db_path\": \"api_server.db\"}", max_size);
    }
    return out;
}

/* ── request-string / compaction-carrier helpers (v706l parity batch) ── */

extern json_t *slermes_json_get(const json_t *obj, const char *key);
extern int context_compressor__is_compaction_summary_message(const json_t *message);

/* PoP: apis_clean_request_string @ gateway/platforms/api_server.py:_clean_request_string */
char *apis_clean_request_string(const char *value) {
    /* Stripped request string, or NULL for absent/non-string values
     * (represented here as NULL input or empty-after-strip). */
    if (!value) return NULL;
    const char *b = value;
    while (*b == ' ' || *b == '\t' || *b == '\n' || *b == '\r') b++;
    if (!*b) return NULL;
    const char *e = b + strlen(b);
    while (e > b && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\n' || e[-1] == '\r')) e--;
    return strndup(b, (size_t)(e - b));
}

/* PoP: apis_is_compressed_summary_message @ gateway/platforms/api_server.py:_is_compressed_summary_message */
bool apis_is_compressed_summary_message(const json_t *message) {
    /* Recognize every model-side compaction carrier shape via the shared
     * compressor content classifier (SessionDB drops the in-process marker). */
    if (!message) return false;
    extern int context_compressor__is_compaction_summary_message(const json_t *msg);
    return context_compressor__is_compaction_summary_message(message) != 0;
}

/* ── request model_options translation (v706m parity batch) ────────── */

static bool apis_str_nonempty_after_trim(const char *s) {
    if (!s) return false;
    for (const char *q = s; *q; q++)
        if (*q != ' ' && *q != '\t' && *q != '\n' && *q != '\r') return true;
    return false;
}

/* PoP: apis_request_reasoning_config @ gateway/platforms/api_server_request_options.py:_request_reasoning_config
 * Translate browser/API model_options into AIAgent reasoning_config JSON.
 * Accepts structured {"reasoning":{enabled,effort}} and/or the compat scalar
 * reasoning_effort. Unknown effort values are ignored, not raised.
 * Returns malloc'd {"enabled":bool[,"effort":str]} or NULL. */
json_t *apis_request_reasoning_config(const json_t *model_options) {
    static const char *EFFORTS[] = { "minimal", "low", "medium", "high", NULL };
    if (!model_options || !json_is_object(model_options)) return NULL;

    const json_t *reasoning = json_obj_get(model_options, "reasoning");
    json_t *effort_node = json_obj_get(model_options, "reasoning_effort");
    bool enabled_false = false, enabled_true = false;
    const char *effort = (effort_node && json_is_string(effort_node))
        ? json_string_value(effort_node) : NULL;

    if (reasoning && json_is_object(reasoning)) {
        const json_t *en = json_obj_get(reasoning, "enabled");
        if (en && en->type == JSON_BOOL)
            { if (en->bool_val) enabled_true = true; else enabled_false = true; }
        const json_t *ef = json_obj_get(reasoning, "effort");
        if (ef && json_is_string(ef)) effort = json_string_value(ef);
    }

    /* normalize effort */
    char norm[32] = "";
    if (effort && *effort) {
        size_t k = 0;
        for (const char *q = effort; *q && k < sizeof(norm)-1; q++, k++)
            norm[k] = (char)tolower((unsigned char)*q);
        /* strip */
        while (k > 0 && norm[k-1] == ' ') norm[--k] = '\0';
        norm[k] = '\0';
    } else {
        norm[0] = '\0';
    }
    if (enabled_false || strcmp(norm, "none") == 0) {
        json_t *out = json_object();
        json_set(out, "enabled", json_new_bool(false));
        return out;
    }
    for (int i = 0; EFFORTS[i]; i++) {
        if (strcmp(norm, EFFORTS[i]) == 0) {
            json_t *out = json_object();
            json_set(out, "enabled", json_new_bool(true));
            json_set(out, "effort", json_string(norm));
            return out;
        }
    }
    if (enabled_true) {
        json_t *out = json_object();
        json_set(out, "enabled", json_new_bool(true));
        return out;
    }
    return NULL;
}

/* PoP: apis_request_service_tier @ gateway/platforms/api_server_request_options.py:_request_service_tier */
char *apis_request_service_tier(const json_t *model_options, bool *is_missing) {
    /* Per-request service_tier override or _REQUEST_OPTION_MISSING sentinel.
     * is_missing=true mirrors Python's MISSING; NULL value means explicit None. */
    *is_missing = true;
    if (!model_options || !json_is_object(model_options)) return NULL;
    const json_t *tier = json_obj_get(model_options, "service_tier");
    if (tier) {
        *is_missing = false;
        if (tier->type == JSON_NULL) return NULL;
        if (json_is_string(tier)) {
            const char *s = json_string_value(tier);
            /* strip */
            while (*s == ' ' || *s == '\t') s++;
            const char *e = s + strlen(s);
            while (e > s && (e[-1] == ' ' || e[-1] == '\t')) e--;
            return (e > s) ? strndup(s, (size_t)(e - s)) : NULL;
        }
        /* non-string raw passes through as its string form */
        char *dump = json_serialize(tier);
        return dump;
    }
    if (json_obj_get(model_options, "fast")) {
        const json_t *fast = json_obj_get(model_options, "fast");
        bool fastv = fast ? json_is_true(fast) : false;
        *is_missing = false;
        return fastv ? strdup("priority") : NULL;
    }
    return NULL;
}

/* PoP: apis_redact_api_error_text @ gateway/platforms/api_server.py:_redact_api_error_text */
char *apis_redact_api_error_text(const char *value, int limit) {
    /* Redact API-bound error text before it crosses the HTTP boundary.
     * Reuses the shared redact_sensitive_text(force=True) port; limit<0
     * means no truncation. */
    extern char *slermes_redact_force(const char *text);
    if (!value) return strdup("");
    char *redacted = slermes_redact_force(value);
    if (limit >= 0 && redacted && strlen(redacted) > (size_t)limit)
        redacted[limit] = '\0';
    return redacted;
}

/* ── client-message projection (v706p parity batch) ────────────────── */

extern json_t *project_compaction_message_for_display(const json_t *message);

static const char *const APIS_COMPACTION_INTERNAL_FIELDS[] = {
    "tool_calls", "finish_reason", "reasoning",
    "reasoning_content", "reasoning_details",
    "codex_reasoning_items", "codex_message_items",
};

/* PoP: apis_project_client_message @ gateway/platforms/api_server.py:_project_client_message */
json_t *apis_project_client_message(const json_t *message) {
    /* Remove model-only compaction scaffolding from a client message.
     * project==NULL means a standalone handoff: emit the hidden empty row
     * (content="", display_kind="hidden") so clients can reconcile stable
     * message identities. */
    if (!message || !json_is_object(message)) return NULL;
    json_t *projected = project_compaction_message_for_display(message);
    if (projected) return projected;

    projected = json_copy(message);
    for (size_t i = 0; i < sizeof(APIS_COMPACTION_INTERNAL_FIELDS) / sizeof(*APIS_COMPACTION_INTERNAL_FIELDS); i++)
        json_obj_del(projected, APIS_COMPACTION_INTERNAL_FIELDS[i]);
    json_set(projected, "content", json_string(""));
    json_set(projected, "display_kind", json_string("hidden"));
    return projected;
}

/* PoP: apis_auto_truncate_response_history @ gateway/platforms/api_server.py:_auto_truncate_response_history */
json_t *apis_auto_truncate_response_history(const json_t *history, int limit) {
    /* Keep recent Responses history without dropping compaction summaries:
     * summaries are preserved wherever they sit; the remaining budget fills
     * from the newest end. limit<=0 or short history returns it unchanged. */
    size_t n = (history && json_is_array(history)) ? json_array_size(history) : 0;
    if (limit <= 0 || (size_t)limit >= n)
        return json_copy(history ? history : json_array());

    /* index compaction summaries */
    size_t summary_idx[256];
    size_t n_summ = 0;
    for (size_t i = 0; i < n && n_summ < 256; i++) {
        const json_t *msg = json_array_get(history, i);
        if (msg && context_compressor__is_compaction_summary_message(msg))
            summary_idx[n_summ++] = i;
    }
    if (n_summ == 0) {
        /* tail slice */
        json_t *out = json_array();
        if (!out) return NULL;
        for (size_t i = n - (size_t)limit; i < n; i++)
            json_array_append(out, json_copy(json_array_get(history, i)));
        return out;
    }

    bool keep[4096];
    memset(keep, 0, sizeof(keep));
    size_t kept = 0;
    for (size_t k = 0; k < n_summ && kept < (size_t)limit; k++, kept++) {
        keep[summary_idx[k]] = true;
    }
    long remaining = (long)limit - (long)n_summ;
    if (remaining > 0) {
        for (size_t idx = n; idx-- > 0 && remaining > 0;) {
            bool is_summary = false;
            for (size_t k = 0; k < n_summ; k++)
                if (summary_idx[k] == idx) { is_summary = true; break; }
            if (!is_summary) { keep[idx] = true; remaining--; }
        }
    }

    json_t *out = json_array();
    if (!out) return NULL;
    for (size_t i = 0; i < n; i++)
        if (keep[i]) json_array_append(out, json_copy(json_array_get(history, i)));
    return out;
}

/* PoP: apis_session_chat_user_message @ gateway/platforms/api_server.py:_session_chat_user_message
 * Parse and normalize session chat message/input like chat completions.
 * Writes normalized content into *out_content* (malloc'd JSON string) and a
 * 400 error JSON into *out_error* on failure. Returns true when ok. */
bool apis_session_chat_user_message(const json_t *body, const char *param,
                                    char **out_content, char **out_error) {
    extern char *aps_normalize_multimodal_content(const char *content_json);
    if (!body || !json_is_object(body)) { *out_content=NULL; *out_error=strdup("{\"error\":\"Missing 'message' field\"}"); return false; }

    const json_t *msg = json_obj_get(body, "message");
    if (!msg || ((msg->type == JSON_STRING) && !msg->str_val[0]))
        msg = json_obj_get(body, "input");
    if (!msg) {
        char buf[160];
        snprintf(buf, sizeof(buf),
                 "{\"error\": {\"code\": \"missing_message\", \"message\": \"Missing '%s' field\"}}",
                 param ? param : "message");
        *out_content = NULL;
        *out_error = strdup(buf);
        return false;
    }

    /* visible payload check: string must be non-empty after trim; arrays non-empty */
    bool has_payload = false;
    if (msg->type == JSON_STRING && msg->str_val && msg->str_val[0]) has_payload = true;
    else if (msg->type == JSON_ARRAY && json_array_size(msg) > 0) has_payload = true;
    if (!has_payload) {
        char buf[160];
        snprintf(buf, sizeof(buf),
                 "{\"error\": {\"code\": \"missing_message\", \"message\": \"Missing '%s' field\"}}",
                 param ? param : "message");
        *out_content = NULL;
        *out_error = strdup(buf);
        return false;
    }

    char *serialized = json_serialize(msg);
    char *normalized = serialized ? aps_normalize_multimodal_content(serialized) : NULL;
    free(serialized);
    *out_content = normalized;   /* may be {"error": ...} shape */
    *out_error = NULL;
    return normalized != NULL;
}

/* ── wave 7 pure leaves ─────────────────────────────────────────────── */

#include "profile_store.h"
#include "base64.h"
#include <sys/stat.h>
#include <sys/types.h>
#include <limits.h>

extern char *validate_media_delivery_path(const char *path);

/* PoP: apis_prefix_names_served_profile @ gateway/platforms/api_server.py:_prefix_names_served_profile
 * True when a /p/<profile>/ prefix names the profile this gateway serves.
 * Single-profile gateways must fail closed on any non-self-referential
 * prefix (#91583 defect 2): only the profile whose SLERMES_HOME matches the
 * gateway's own home may fall through. */
bool apis_prefix_names_served_profile(const char *profile) {
    if (!profile || !*profile) return false;
    char *canon = profile_normalize_name(profile);
    if (!canon) return false; /* empty name -> ValueError -> fail closed */
    char *target = profile_dir_for(canon);
    char *home = profile_default_home();
    bool matches = false;
    if (target && home) {
        char rtarget[PATH_MAX];
        char rhome[PATH_MAX];
        char *a = realpath(target, rtarget);
        char *b = realpath(home, rhome);
        /* Python resolve(strict=False) also succeeds for nonexistent paths;
         * fall back to the lexical comparison when realpath fails. */
        if (a && b)
            matches = strcmp(a, b) == 0;
        else
            matches = strcmp(target, home) == 0;
    }
    free(canon);
    free(target);
    free(home);
    return matches;
}

/* PoP: apis_approval_event_choices @ gateway/platforms/api_server.py:_approval_event_choices
 * Choice buttons offered for an approval event. smart_denied or a missing
 * session allowance collapses to once/deny; permanent allowance adds
 * "always". Returns malloc'd JSON array string. */
char *apis_approval_event_choices(bool smart_denied, bool allow_session,
                                  bool allow_permanent) {
    if (smart_denied || !allow_session)
        return strdup("[\"once\", \"deny\"]");
    if (allow_permanent)
        return strdup("[\"once\", \"session\", \"always\", \"deny\"]");
    return strdup("[\"once\", \"session\", \"deny\"]");
}

/* PoP: apis_apply_runtime_agent_overrides @ gateway/platforms/api_server.py:_apply_runtime_agent_overrides
 * Merge resolved provider/runtime fields into runtime_kwargs in place.
 * Only known override keys are honored; null values are skipped; "args"
 * is always stored as a fresh list copy. Returns runtime_kwargs. */
json_t *apis_apply_runtime_agent_overrides(json_t *runtime_kwargs,
                                           const json_t *overrides) {
    static const char *const KEYS[] = {
        "api_key", "base_url", "provider", "api_mode",
        "command", "args", "credential_pool", "max_tokens", NULL
    };
    if (!runtime_kwargs) return NULL;
    if (!overrides || !json_is_object(overrides)) return runtime_kwargs;
    for (int i = 0; KEYS[i]; i++) {
        const json_t *v = json_obj_get(overrides, KEYS[i]);
        if (!v || v->type == JSON_NULL) continue;
        if (strcmp(KEYS[i], "args") == 0 && json_is_array(v))
            json_set(runtime_kwargs, "args", json_copy(v));
        else
            json_set(runtime_kwargs, KEYS[i], json_copy(v));
    }
    return runtime_kwargs;
}

/* PoP: apis_request_agent_overrides @ gateway/platforms/api_server.py:_request_agent_overrides
 * Extract per-request model/provider/options for _run_agent. The virtual
 * /v1/models alias counts as "use the gateway default"; a bare model is
 * only honored when allow_bare_model (direct_model_requests config or a
 * Slermes-native endpoint), while an explicit provider is always honored.
 * Returns a malloc'd JSON object (possibly empty). */
json_t *apis_request_agent_overrides(const json_t *body,
                                     const char *virtual_model,
                                     bool allow_bare_model) {
    json_t *out = json_object();
    if (!out) return NULL;
    if (!body || !json_is_object(body)) return out;

    const json_t *pv = json_obj_get(body, "provider");
    char *provider = (pv && json_is_string(pv)) ? apis_clean_request_string(pv->str_val) : NULL;
    if (provider)
        json_set(out, "requested_provider", json_string(provider));

    const json_t *mv = json_obj_get(body, "model");
    char *model = (mv && json_is_string(mv)) ? apis_clean_request_string(mv->str_val) : NULL;
    bool differs_from_virtual = model && (!virtual_model || strcmp(model, virtual_model) != 0);
    if (model && differs_from_virtual && (provider || allow_bare_model))
        json_set(out, "requested_model", json_string(model));

    const json_t *opts = json_obj_get(body, "model_options");
    if (opts && json_is_object(opts))
        json_set(out, "model_options", json_copy(opts));

    free(provider);
    free(model);
    return out;
}

/* PoP: apis_check_api_server_requirements @ gateway/platforms/api_server.py:check_api_server_requirements
 * LIVE returns AIOHTTP_AVAILABLE (import guard). The C port's HTTP server
 * is native and always linked, so the dependency is always available. */
bool apis_check_api_server_requirements(void) {
    return true;
}

/* ── MEDIA:-tag → inline data-URL rewriting (_resolve_media_to_data_urls) ── */

#define APIS_MEDIA_DATA_URL_MAX_BYTES (5 * 1024 * 1024)

static const char *apis_media_image_mime(const char *suffix) {
    /* _MEDIA_IMG_EXT / _MEDIA_MIME from api_server.py */
    static const struct { const char *ext; const char *mime; } M[] = {
        {".png", "image/png"}, {".jpg", "image/jpeg"},
        {".jpeg", "image/jpeg"}, {".gif", "image/gif"},
        {".webp", "image/webp"}, {".bmp", "image/bmp"}, {NULL, NULL}
    };
    for (int i = 0; M[i].ext; i++)
        if (strcasecmp(suffix, M[i].ext) == 0) return M[i].mime;
    return NULL;
}

static bool apis_is_decor(char c) {
    return c == '`' || c == '"' || c == '\'' || c == '*' || c == '_';
}

/* Read file + padded-base64 encode; returns malloc'd "data:<mime>;base64,<b64>"
 * or NULL when the media must be left untouched. */
static char *apis_media_to_data_url(const char *path_str) {
    /* validate_media_delivery_path() strips wrapping quotes/backticks and
     * trailing punctuation internally, same as MEDIA_TAG_CLEANUP_RE's other
     * callers rely on. */
    char *safe_path = validate_media_delivery_path(path_str);
    if (!safe_path || !safe_path[0]) { free(safe_path); return NULL; }

    const char *suffix = strrchr(safe_path, '.');
    const char *mime = suffix ? apis_media_image_mime(suffix) : NULL;
    if (!mime) { free(safe_path); return NULL; }

    struct stat st;
    if (stat(safe_path, &st) != 0 || !S_ISREG(st.st_mode) ||
        st.st_size > APIS_MEDIA_DATA_URL_MAX_BYTES) {
        free(safe_path);
        return NULL;
    }
    FILE *f = fopen(safe_path, "rb");
    free(safe_path);
    if (!f) return NULL;
    size_t cap = (size_t)st.st_size;
    unsigned char *buf = malloc(cap ? cap : 1);
    size_t nread = buf ? fread(buf, 1, cap, f) : 0;
    fclose(f);
    if (!buf || nread != cap) { free(buf); return NULL; }

    char *b64 = base64_encode(buf, nread);
    free(buf);
    if (!b64) return NULL;
    /* libbase64 emits unpadded output; data URLs use RFC 4648 padding. */
    size_t bl = strlen(b64);
    size_t pad = (4 - (bl % 4)) % 4;
    char *padded = malloc(bl + pad + 1);
    if (!padded) { free(b64); return NULL; }
    memcpy(padded, b64, bl);
    for (size_t i = 0; i < pad; i++) padded[bl + i] = '=';
    padded[bl + pad] = '\0';
    free(b64);

    char *out = NULL;
    asprintf(&out, "![image](data:%s;base64,%s)", mime, padded);
    free(padded);
    return out;
}

/* PoP: apis_resolve_media_to_data_urls @ gateway/platforms/api_server.py:_resolve_media_to_data_urls
 * Replace ``MEDIA:<image path>`` tags with inline markdown base64 data URLs
 * so remote OpenAI-compatible frontends can see server-local images. Uses
 * the same anchored tag matcher (optional decor quotes, absolute/~//drive
 * path with a known extension, boundary lookahead) and the shared
 * validate_media_delivery_path safety check every platform adapter goes
 * through; non-image, oversized, or unvalidated paths stay untouched. */
char *apis_resolve_media_to_data_urls(const char *text) {
    if (!text || !strstr(text, "MEDIA:")) return strdup(text ? text : "");

    size_t cap = strlen(text) * 2 + 16;
    char *out = malloc(cap);
    if (!out) return strdup(text);
    size_t w = 0;
#define APIS_EMIT(s, n) do { \
        while (w + (n) + 1 > cap) { cap *= 2; char *nb = realloc(out, cap); \
            if (!nb) { free(out); return NULL; } out = nb; } \
        memcpy(out + w, (s), (n)); w += (n); } while (0)

    const char *s = text;
    const char *kw;
    while ((kw = strstr(s, "MEDIA:")) != NULL) {
        /* optional decor run immediately before MEDIA: (`"'*_ up to 3) */
        const char *tag_start = kw;
        for (int back = 0; back < 3 && tag_start > text &&
                           apis_is_decor(tag_start[-1]); back++)
            tag_start--;

        /* parse the anchored tag body after MEDIA: */
        const char *p = kw + 6;
        while (*p == ' ' || *p == '\t') p++;
        char q = 0;
        if (*p == '`' || *p == '"' || *p == '\'') { q = *p; p++; }
        /* path anchor: ~/, /, or drive letter X:/ X:\ */
        bool anchored =
            (*p == '/' && p[1] != '/') ||
            (p[0] == '~' && p[1] == '/') ||
            (((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) &&
             p[1] == ':' && (p[2] == '/' || p[2] == '\\'));
        const char *path_start = p;
        const char *path_end = NULL;
        if (anchored) {
            const char *r = p;
            while (*r && *r != '\n' && !strchr(" \t`\"',;:)]}!", *r) &&
                   !(r[0] == '.' && (r[1] == '\0' || r[1] == ' ')))
                r++;
            path_end = r;
        }
        bool replaced = false;
        if (path_end && path_end > path_start) {
            size_t raw_len = (size_t)(path_end - path_start);
            char *raw = strndup(path_start, raw_len);
            /* inner path: strip matching quote/backtick pair */
            char *inner = raw;
            size_t il = strlen(inner);
            if (il >= 2 && inner[0] == inner[il - 1] &&
                strchr("`\"'", inner[0])) {
                inner[il - 1] = '\0';
                inner++;
            }
            char *data_url = q ? NULL : apis_media_to_data_url(raw);
            if (!data_url && q)
                data_url = apis_media_to_data_url(inner);
            free(raw);
            if (data_url) {
                /* emit everything before the tag start, then the rewrite */
                APIS_EMIT(s, (size_t)(tag_start - s));
                APIS_EMIT(data_url, strlen(data_url));
                free(data_url);
                /* consume rest of matched span: closing quote, trailing
                 * decor chars (up to 3) and one optional '.' terminator */
                s = path_end;
                if (q && *s == q) s++;
                int decor = 0;
                while (decor < 3 && apis_is_decor(*s)) { s++; decor++; }
                if (*s == '.' && (s[1] == '\0' || s[1] == ' '))
                    s++; /* regex trailing "\\.?" before boundary */
                replaced = true;
            }
        }
        if (!replaced) {
            /* leave this occurrence verbatim and resume after it */
            APIS_EMIT(s, (size_t)(kw - s) + 6);
            s = kw + 6;
        }
    }
    APIS_EMIT(s, strlen(s));
#undef APIS_EMIT
    out[w] = '\0';
    return out;
}

/* PoPs (batch1 cores): _clean_log_value/_clean_runtime_id/_coerce_request_bool/
 * _coerce_port/_expected_api_key/_cors_headers_for_origin/_derive_chat_session_id/
 * _split_provider_prefixed_model @ gateway/platforms/api_server.py. */
static void gw_apis_strip_range(const char *s, const char **start, size_t *len) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p && isspace(*p)) p++;
    size_t l = strlen((const char *)p);
    while (l > 0 && isspace((unsigned char)p[l - 1])) l--;
    *start = (const char *)p;
    *len = l;
}

static long long gw_apis_cp_len_bytes(const char *s, size_t len) {
    long long n = 0;
    for (size_t i = 0; i < len; i++)
        if (((unsigned char)s[i] & 0xC0) != 0x80) n++;
    return n;
}

static void gw_apis_trunc_cp(const char *s, size_t len, long long max_cp,
                             char *out, size_t out_size) {
    long long cps = 0;
    size_t n = 0;
    for (size_t i = 0; i < len && cps < max_cp; i++) {
        unsigned char c = (unsigned char)s[i];
        if ((c & 0xC0) != 0x80) cps++;
        if (n + 1 < out_size) out[n++] = (char)c;
    }
    out[n] = '\0';
}

void gw_apis_clean_log_core(const char *value, int is_null, long long max_len,
                            char *out, size_t out_size) {
    if (is_null || !value) { out[0] = '\0'; return; }
    char buf[8192];
    size_t n = 0;
    for (size_t i = 0; value[i] && n < sizeof(buf) - 1; i++)
        buf[n++] = (value[i] == '\r' || value[i] == '\n') ? ' ' : value[i];
    buf[n] = '\0';
    const char *s;
    size_t len;
    gw_apis_strip_range(buf, &s, &len);
    gw_apis_trunc_cp(s, len, max_len, out, out_size);
}

void gw_apis_clean_runtime_core(const char *value, int is_null, int has_nul,
                                long long max_len, char *out, size_t out_size) {
    if (is_null || !value) { out[0] = '\0'; return; }
    if (has_nul) { out[0] = '\0'; return; }
    const char *s;
    size_t len;
    gw_apis_strip_range(value, &s, &len);
    if (gw_apis_cp_len_bytes(s, len) > max_len) { out[0] = '\0'; return; }
    for (size_t i = 0; i < len; i++)
        if (s[i] == '\r' || s[i] == '\n') { out[0] = '\0'; return; }
    if (len >= out_size) len = out_size - 1;
    memcpy(out, s, len);
    out[len] = '\0';
}

int gw_apis_coerce_bool_core(int kind, int bool_val, const char *str_val,
                             double num_val, int default_on) {
    switch (kind) {
        case 0: return bool_val ? 1 : 0;
        case 1: return default_on ? 1 : 0;
        case 2: {
            if (!str_val) return default_on ? 1 : 0;
            const char *s;
            size_t len;
            gw_apis_strip_range(str_val, &s, &len);
            char buf[128];
            if (len >= sizeof(buf)) len = sizeof(buf) - 1;
            memcpy(buf, s, len);
            buf[len] = '\0';
            for (size_t i = 0; buf[i]; i++) buf[i] = tolower((unsigned char)buf[i]);
            if (!strcmp(buf, "1") || !strcmp(buf, "true") || !strcmp(buf, "yes") ||
                !strcmp(buf, "on"))
                return 1;
            if (!strcmp(buf, "0") || !strcmp(buf, "false") || !strcmp(buf, "no") ||
                !strcmp(buf, "off"))
                return 0;
            return default_on ? 1 : 0;
        }
        case 3: return num_val != 0.0 ? 1 : 0;
        default: return default_on ? 1 : 0;
    }
}

long long gw_apis_coerce_port_core(int kind, double num_val,
                                   const char *str_val, long long default_port) {
    switch (kind) {
        case 0: return (long long)num_val;
        case 3: return (long long)num_val;
        case 2: {
            if (!str_val) return default_port;
            const char *s;
            size_t len;
            gw_apis_strip_range(str_val, &s, &len);
            if (len == 0) return default_port;
            size_t i = 0;
            if (s[i] == '+' || s[i] == '-') i++;
            if (i >= len) return default_port;
            for (; i < len; i++) {
                unsigned char c = (unsigned char)s[i];
                if (!(isdigit(c) || c == '_')) return default_port;
            }
            /* underscores only between digits per Python int() */
            return strtoll(s, NULL, 10);
        }
        default: return default_port;
    }
}

void gw_apis_expected_key_core(int profile_default_or_absent,
                               const char *self_key, const char *secret_val,
                               int usable, int secret_raises,
                               char *out, size_t out_size) {
    if (profile_default_or_absent) {
        snprintf(out, out_size, "%s", self_key ? self_key : "");
        return;
    }
    if (secret_raises) { out[0] = '\0'; return; }
    snprintf(out, out_size, "%s", usable ? (secret_val ? secret_val : "") : "");
}

void gw_apis_cors_core(const char *origin, int origins_nonempty,
                       int has_star, int listed, char *out, size_t out_size) {
    if (!origin || !*origin || !origins_nonempty) { snprintf(out, out_size, "none"); return; }
    const char *base = "Access-Control-Allow-Headers=Authorization, Content-Type, Idempotency-Key, X-Slermes-Session-Id;Access-Control-Allow-Methods=GET, POST, DELETE, OPTIONS";
    if (has_star) {
        snprintf(out, out_size, "%s;Access-Control-Allow-Origin=*;Access-Control-Max-Age=600", base);
        return;
    }
    if (!listed) { snprintf(out, out_size, "none"); return; }
    snprintf(out, out_size,
             "%s;Access-Control-Allow-Origin=%s;Access-Control-Max-Age=600;Vary=Origin",
             base, origin);
}

/* --- SHA-256 (FIPS 180-4), compact implementation --- */
typedef struct {
    unsigned int h[8];
    unsigned long long len;
    unsigned char buf[64];
    size_t buflen;
} gw_apis_sha256_ctx;

static const unsigned int gw_apis_k[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u,
    0x923f82a4u, 0xab1c5ed5u, 0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u,
    0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u, 0xe49b69c1u, 0xefbe4786u,
    0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u,
    0x06ca6351u, 0x14292967u, 0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u,
    0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u, 0xa2bfe8a1u, 0xa81a664bu,
    0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au,
    0x5b9cca4fu, 0x682e6ff3u, 0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u,
    0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u};

#define GW_APIS_ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void gw_apis_sha256_block(gw_apis_sha256_ctx *c, const unsigned char *p) {
    unsigned int w[64];
    for (int i = 0; i < 16; i++)
        w[i] = ((unsigned int)p[i * 4] << 24) | ((unsigned int)p[i * 4 + 1] << 16) |
               ((unsigned int)p[i * 4 + 2] << 8) | (unsigned int)p[i * 4 + 3];
    for (int i = 16; i < 64; i++) {
        unsigned int s0 = GW_APIS_ROTR(w[i - 15], 7) ^ GW_APIS_ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        unsigned int s1 = GW_APIS_ROTR(w[i - 2], 17) ^ GW_APIS_ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    unsigned int a = c->h[0], b = c->h[1], cc = c->h[2], d = c->h[3];
    unsigned int e = c->h[4], f = c->h[5], g = c->h[6], h = c->h[7];
    for (int i = 0; i < 64; i++) {
        unsigned int s1 = GW_APIS_ROTR(e, 6) ^ GW_APIS_ROTR(e, 11) ^ GW_APIS_ROTR(e, 25);
        unsigned int ch = (e & f) ^ (~e & g);
        unsigned int t1 = h + s1 + ch + gw_apis_k[i] + w[i];
        unsigned int s0 = GW_APIS_ROTR(a, 2) ^ GW_APIS_ROTR(a, 13) ^ GW_APIS_ROTR(a, 22);
        unsigned int maj = (a & b) ^ (a & cc) ^ (b & cc);
        unsigned int t2 = s0 + maj;
        h = g; g = f; f = e; e = d + t1; d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->h[0] += a; c->h[1] += b; c->h[2] += cc; c->h[3] += d;
    c->h[4] += e; c->h[5] += f; c->h[6] += g; c->h[7] += h;
}

static void gw_apis_sha256_hex16(const unsigned char *data, size_t len,
                                  char *out, size_t out_size) {
    gw_apis_sha256_ctx c;
    unsigned int h0[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                          0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    memcpy(c.h, h0, sizeof(c.h));
    c.len = len;
    c.buflen = 0;
    size_t off = 0;
    while (len - off >= 64) {
        gw_apis_sha256_block(&c, data + off);
        off += 64;
    }
    unsigned char tail[128];
    size_t rem = len - off;
    memcpy(tail, data + off, rem);
    tail[rem++] = 0x80;
    size_t total = rem <= 56 ? 64 : 128;
    memset(tail + rem, 0, total - rem);
    unsigned long long bits = (unsigned long long)c.len * 8;
    for (int i = 0; i < 8; i++) tail[total - 1 - i] = (unsigned char)(bits >> (i * 8));
    gw_apis_sha256_block(&c, tail);
    if (total == 128) gw_apis_sha256_block(&c, tail + 64);
    snprintf(out, out_size, "%08x%08x%08x%08x", c.h[0], c.h[1], c.h[2], c.h[3]);
}

void gw_apis_derive_core(const char *system_prompt, const char *first_user,
                         const char *profile, int names_launch,
                         char *out, size_t out_size) {
    char seed[16384];
    const char *sp = system_prompt ? system_prompt : "";
    const char *fu = first_user ? first_user : "";
    if (profile && *profile && strcmp(profile, "default") != 0 && !names_launch) {
        snprintf(seed, sizeof(seed), "%s", profile);
        size_t l = strlen(seed);
        seed[l++] = '\0';
        snprintf(seed + l, sizeof(seed) - l, "%s\n%s", sp, fu);
    } else {
        snprintf(seed, sizeof(seed), "%s\n%s", sp, fu);
    }
    char hex[65];
    gw_apis_sha256_hex16((const unsigned char *)seed, strlen(seed) + 0, hex, sizeof(hex));
    /* NOTE: seed may contain embedded NUL (profile separator); length must
     * account for it -> recompute length via parts */
    if (profile && *profile && strcmp(profile, "default") != 0 && !names_launch) {
        size_t total = strlen(profile) + 1 + strlen(sp) + 1 + strlen(fu);
        gw_apis_sha256_hex16((const unsigned char *)seed, total, hex, sizeof(hex));
    }
    snprintf(out, out_size, "api-%.16s", hex);
}

void gw_apis_split_provider_core(const char *model, char *out, size_t out_size) {
    char cleaned[1024];
    gw_apis_clean_runtime_core(model, model == NULL, 0, 200, cleaned, sizeof(cleaned));
    const char *sep = strstr(cleaned, "::");
    if (sep) {
        char provider[256];
        size_t plen = sep - cleaned;
        if (plen < sizeof(provider)) {
            memcpy(provider, cleaned, plen);
            provider[plen] = '\0';
            const char *raw = sep + 2;
            const char *rs;
            size_t rl;
            gw_apis_strip_range(raw, &rs, &rl);
            int pok = plen >= 2 && plen <= 64;
            for (size_t i = 0; i < plen && pok; i++) {
                unsigned char ch = (unsigned char)provider[i];
                if (!(isalnum(ch) || ch == '_' || ch == '.' || ch == '-')) pok = 0;
            }
            if (pok && rl > 0) {
                char rawbuf[1024];
                if (rl >= sizeof(rawbuf)) rl = sizeof(rawbuf) - 1;
                memcpy(rawbuf, rs, rl);
                rawbuf[rl] = '\0';
                snprintf(out, out_size, "%s|%s", provider, rawbuf);
                return;
            }
        }
    }
    snprintf(out, out_size, "|%s", cleaned);
}

/* PoP (batch2 core): _auto_truncate_response_history @ gateway/platforms/api_server.py. */
void gw_apis_truncate_core(const char *ids_csv, const char *summary_mask_csv,
                           long long limit, char *out, size_t out_size) {
    char ids[64][256];
    int flags[64];
    int n = 0;
    const char *p = ids_csv ? ids_csv : "";
    const char *q = summary_mask_csv ? summary_mask_csv : "";
    while (*p && n < 64) {
        const char *comma = strchr(p, ',');
        size_t len = comma ? (size_t)(comma - p) : strlen(p);
        if (len >= sizeof(ids[n])) len = sizeof(ids[n]) - 1;
        memcpy(ids[n], p, len);
        ids[n][len] = '\0';
        flags[n] = q && q[0] == '1';
        n++;
        if (!comma) break;
        p = comma + 1;
        if (q && *q) q++;
        if (q && *q == ',') q++;
    }
    out[0] = '\0';
    if (limit <= 0 || n <= limit) {
        for (int i = 0; i < n; i++) {
            if (i) strncat(out, ",", out_size - strlen(out) - 1);
            strncat(out, ids[i], out_size - strlen(out) - 1);
        }
        return;
    }
    int kept[64];
    int nkept = 0;
    int has_summary = 0;
    for (int i = 0; i < n; i++) if (flags[i]) has_summary = 1;
    if (!has_summary) {
        for (int i = (int)(n - limit); i < n; i++) kept[nkept++] = i;
    } else {
        int rem = (int)limit;
        for (int i = 0; i < n && nkept < limit; i++)
            if (flags[i]) { kept[nkept++] = i; rem--; }
        if (rem > 0) {
            for (int i = n - 1; i >= 0 && rem > 0; i--) {
                if (flags[i]) continue;
                int dup = 0;
                for (int j = 0; j < nkept; j++) if (kept[j] == i) dup = 1;
                if (dup) continue;
                kept[nkept++] = i;
                rem--;
            }
        }
        /* sort kept ascending (insertion sort, small n) */
        for (int i = 0; i < nkept; i++)
            for (int j = i + 1; j < nkept; j++)
                if (kept[j] < kept[i]) { int tmp = kept[i]; kept[i] = kept[j]; kept[j] = tmp; }
    }
    for (int i = 0; i < nkept; i++) {
        if (i) strncat(out, ",", out_size - strlen(out) - 1);
        strncat(out, ids[kept[i]], out_size - strlen(out) - 1);
    }
}

/* PoPs (batch3 cores): _parse_nonnegative_int/_parse_cors_origins/_sse_frame
 * @ gateway/platforms/api_server.py. */
long long gw_apis_parse_nonneg_core(int kind, double num_val,
                                    const char *str_val, long long default_v,
                                    long long maximum) {
    long long parsed;
    if (kind == 3) {
        parsed = (long long)num_val;
    } else if (kind == 2) {
        long long v = gw_apis_coerce_port_core(2, 0.0, str_val, -999999999LL);
        if (v == -999999999LL) return default_v;
        parsed = v;
    } else if (kind == 0) {
        parsed = (long long)num_val;
    } else {
        return default_v;
    }
    if (parsed < 0) return default_v;
    return parsed < maximum ? parsed : maximum;
}

void gw_apis_parse_cors_core(const char *csv, char *out, size_t out_size) {
    out[0] = '\0';
    if (!csv) return;
    const char *p = csv;
    while (*p) {
        const char *comma = strchr(p, ',');
        size_t len = comma ? (size_t)(comma - p) : strlen(p);
        const char *s;
        size_t sl;
        char piece[1024];
        if (len >= sizeof(piece)) len = sizeof(piece) - 1;
        memcpy(piece, p, len);
        piece[len] = '\0';
        gw_apis_strip_range(piece, &s, &sl);
        if (sl > 0) {
            if (*out) strncat(out, "|", out_size - strlen(out) - 1);
            size_t copy = sl < out_size - strlen(out) - 1 ? sl : out_size - strlen(out) - 1;
            strncat(out, s, copy);
        }
        if (!comma) break;
        p = comma + 1;
    }
}

void gw_apis_sse_core(const char *json_str, const char *event,
                      int has_id, long long id_val, char *out, size_t out_size) {
    char prefix[512];
    prefix[0] = '\0';
    if (has_id) snprintf(prefix, sizeof(prefix), "id: %lld\n", id_val);
    if (event && *event) {
        char piece[256];
        snprintf(piece, sizeof(piece), "event: %s\n", event);
        strncat(prefix, piece, sizeof(prefix) - strlen(prefix) - 1);
    }
    snprintf(out, out_size, "%sdata: %s\n\n", prefix, json_str ? json_str : "null");
}

/* PoP (batch4 core): full SHA-256 hex for _make_request_fingerprint. */
void gw_apis_sha256_full(const unsigned char *data, size_t len,
                         char *out, size_t out_size) {
    gw_apis_sha256_ctx c;
    unsigned int h0[8] = {0x6a09e667u, 0xbb67ae85u, 0x3c6ef372u, 0xa54ff53au,
                          0x510e527fu, 0x9b05688cu, 0x1f83d9abu, 0x5be0cd19u};
    memcpy(c.h, h0, sizeof(c.h));
    c.len = len;
    c.buflen = 0;
    size_t off = 0;
    while (len - off >= 64) {
        gw_apis_sha256_block(&c, data + off);
        off += 64;
    }
    unsigned char tail[128];
    size_t rem = len - off;
    memcpy(tail, data + off, rem);
    tail[rem++] = 0x80;
    size_t total = rem <= 56 ? 64 : 128;
    memset(tail + rem, 0, total - rem);
    unsigned long long bits = (unsigned long long)c.len * 8;
    for (int i = 0; i < 8; i++) tail[total - 1 - i] = (unsigned char)(bits >> (i * 8));
    gw_apis_sha256_block(&c, tail);
    if (total == 128) gw_apis_sha256_block(&c, tail + 64);
    snprintf(out, out_size,
             "%08x%08x%08x%08x%08x%08x%08x%08x",
             c.h[0], c.h[1], c.h[2], c.h[3], c.h[4], c.h[5], c.h[6], c.h[7]);
}
