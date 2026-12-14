/*
 * session_turns.c -- ports of session_rules/turns.py content-shape helpers.
 *
 *   _text_from_part(part)            -> str
 *   flatten_message_text(content, sep) -> str
 *   is_content_blank(content)        -> bool
 *
 * Python:
 *   _NON_TEXT_PART_TYPES = {"image","image_url","input_image","audio","input_audio"}
 *   _TEXT_KEYS = ("text","content","input_text","output_text","summary_text")
 *   _field(value, key) = value.get(key) if isinstance(value, Mapping) else getattr(value, key, None)
 *
 * JSON has no attribute access, so a mapping is a JSON object and everything else has no fields.
 * Each entry point takes/returns JSON so a water-cup harness can compare them directly; non-object
 * parts answer "" exactly like _field returning None does.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "hermes_json.h"

static const char *const ST_NON_TEXT[] = {"image", "image_url", "input_image", "audio", "input_audio"};
static const char *const ST_TEXT_KEYS[] = {"text", "content", "input_text", "output_text", "summary_text"};

/* str(x or "").strip().lower() over the six Python whitespace characters. */
static char *st_norm_lower(const char *s) {
    if (!s) return strdup("");
    while (*s == 32 || *s == 9 || *s == 10 || *s == 13 || *s == 12 || *s == 11) s++;
    size_t n = strlen(s);
    while (n > 0) {
        unsigned char c = (unsigned char)s[n - 1];
        if (c == 32 || c == 9 || c == 10 || c == 13 || c == 12 || c == 11) n--;
        else break;
    }
    char *out = strndup(s, n);
    if (!out) return strdup("");
    for (char *p = out; *p; p++) if (*p >= 'A' && *p <= 'Z') *p = (char)(*p + 32);
    return out;
}

/* _text_from_part(part) -> malloc'd string */
static char *st_text_from_part(const json_t *part) {
    if (!part || part->type == JSON_NULL) return strdup("");
    if (part->type == JSON_STRING) {
        const char *s = json_node_get_string(part);
        return strdup(s ? s : "");
    }
    if (part->type != JSON_OBJECT) return strdup("");

    const json_t *type_node = json_obj_get(part, "type");
    char *type = st_norm_lower(type_node && type_node->type == JSON_STRING
                                ? json_node_get_string(type_node) : "");
    for (size_t i = 0; i < sizeof(ST_NON_TEXT) / sizeof(ST_NON_TEXT[0]); i++) {
        if (strcmp(type, ST_NON_TEXT[i]) == 0) { free(type); return strdup(""); }
    }
    free(type);

    for (size_t i = 0; i < sizeof(ST_TEXT_KEYS) / sizeof(ST_TEXT_KEYS[0]); i++) {
        const json_t *v = json_obj_get(part, ST_TEXT_KEYS[i]);
        if (v && v->type == JSON_STRING) {
            const char *s = json_node_get_string(v);
            return strdup(s ? s : "");
        }
    }
    return strdup("");
}

static void st_sb(char **buf, size_t *len, size_t *cap, const char *text) {
    if (!text) return;
    size_t add = strlen(text);
    if (*len + add + 1 > *cap) {
        size_t nc = (*len + add + 1) * 2;
        char *nb = realloc(*buf, nc);
        if (!nb) return;
        *buf = nb;
        *cap = nc;
    }
    memcpy(*buf + *len, text, add);
    *len += add;
    (*buf)[*len] = 0;
}

/* flatten_message_text(content, sep) -> malloc'd string */
static char *st_flatten(const json_t *content, const char *sep) {
    if (!content || content->type == JSON_NULL) return strdup("");
    if (content->type == JSON_STRING) {
        const char *s = json_node_get_string(content);
        return strdup(s ? s : "");
    }
    if (content->type == JSON_ARRAY) {
        char *buf = NULL; size_t len = 0, cap = 0;
        st_sb(&buf, &len, &cap, "");
        size_t idx = 0; const json_t *item; bool first = true;
        while ((item = json_array_get(content, idx++)) != NULL) {
            char *chunk = st_text_from_part(item);
            if (chunk && *chunk) {
                if (!first) st_sb(&buf, &len, &cap, sep);
                st_sb(&buf, &len, &cap, chunk);
                first = false;
            }
            free(chunk);
        }
        return buf ? buf : strdup("");
    }
    char *text = st_text_from_part(content);
    if (text && *text) return text;
    free(text);
    /* str(content) for a non-string, non-list, non-text part: JSON text is the closest faithful
     * rendering, and _text_from_part already answered "" for the structured shapes. */
    if (content->type == JSON_OBJECT) {
        char *s = json_serialize(content);
        return s ? s : strdup("");
    }
    return strdup("");
}

/* is_content_blank(content) -> bool */
static bool st_is_blank(const json_t *content) {
    if (!content || content->type == JSON_NULL) return true;
    if (content->type == JSON_STRING) {
        const char *s = json_node_get_string(content);
        if (!s) return true;
        while (*s) {
            char c = *s;
            if (c != 32 && c != 9 && c != 10 && c != 13 && c != 12 && c != 11) return false;
            s++;
        }
        return true;
    }
    if (content->type == JSON_ARRAY) {
        char *buf = NULL; size_t len = 0, cap = 0;
        st_sb(&buf, &len, &cap, "");
        size_t idx = 0; const json_t *p;
        while ((p = json_array_get(content, idx++)) != NULL) {
            if (p->type != JSON_OBJECT) continue;
            const json_t *type_node = json_obj_get(p, "type");
            if (!type_node || type_node->type != JSON_STRING) continue;
            const char *t = json_node_get_string(type_node);
            if (!t || strcmp(t, "text") != 0) continue;
            const json_t *text_node = json_obj_get(p, "text");
            if (text_node && text_node->type == JSON_STRING) {
                const char *s = json_node_get_string(text_node);
                if (s) st_sb(&buf, &len, &cap, s);
            }
        }
        bool blank = true;
        if (buf) {
            for (const char *q = buf; *q; q++) {
                char c = *q;
                if (c != 32 && c != 9 && c != 10 && c != 13 && c != 12 && c != 11) { blank = false; break; }
            }
        }
        free(buf);
        return blank;
    }
    return false;
}

/* ---- gate entry points: JSON in, JSON out ------------------------------- */

char *st_text_from_part_json(const char *part_json) {
    json_t *root = part_json ? json_parse(part_json, NULL) : NULL;
    char *text = st_text_from_part(root);
    json_t *out = json_string(text ? text : "");
    char *s = out ? json_serialize(out) : strdup("\"\"");
    if (out) json_free(out);
    free(text);
    if (root) json_free(root);
    return s ? s : strdup("\"\"");
}

char *st_flatten_message_text_json(const char *content_json, const char *sep) {
    json_t *root = content_json ? json_parse(content_json, NULL) : NULL;
    char *text = st_flatten(root, sep ? sep : "\n");
    json_t *out = json_string(text ? text : "");
    char *s = out ? json_serialize(out) : strdup("\"\"");
    if (out) json_free(out);
    free(text);
    if (root) json_free(root);
    return s ? s : strdup("\"\"");
}

char *st_is_content_blank_json(const char *content_json) {
    json_t *root = content_json ? json_parse(content_json, NULL) : NULL;
    bool blank = st_is_blank(root);
    if (root) json_free(root);
    return strdup(blank ? "true" : "false");
}
