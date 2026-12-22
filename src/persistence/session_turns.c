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
#include "slermes_json.h"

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

/* ---- multimodal tool-result envelope ------------------------------------
 *   _is_multimodal_tool_result(value) = isinstance(value, dict)
 *       and value.get("_multimodal") is True and isinstance(value.get("content"), list)
 *   _multimodal_text_summary(value):
 *       str  -> value
 *       multimodal envelope -> str(text_summary) when truthy,
 *                              else "\n".join(str(p.get("text","")) for p in content if p.type=="text")
 *                                   or "[multimodal tool result]"
 *       else -> json.dumps(value, default=str)
 *
 * `is True` is identity, so only JSON `true` qualifies -- 1 and "true" do not.
 */

/* Python repr (str(dict) / str(list) / str(str)): single quotes, True/False/None spellings.
 * _multimodal_text_summary answers str(value["text_summary"]) for a non-string summary, so a
 * JSON object renders as {'k': 1} -- Python's repr -- not as {"k": 1}. */
static void st_repr_into(const json_t *node, char **buf, size_t *len, size_t *cap);

static void st_repr_str(const char *s, char **buf, size_t *len, size_t *cap) {
    st_sb(buf, len, cap, "'");
    for (const char *q = s ? s : ""; *q; q++) {
        if (*q == 39 || *q == 92) { char esc[3] = {92, *q, 0}; st_sb(buf, len, cap, esc); }
        else if (*q == 10) st_sb(buf, len, cap, "\\n");
        else { char one[2] = {*q, 0}; st_sb(buf, len, cap, one); }
    }
    st_sb(buf, len, cap, "'");
}

static void st_repr_into(const json_t *node, char **buf, size_t *len, size_t *cap) {
    if (!node || node->type == JSON_NULL) { st_sb(buf, len, cap, "None"); return; }
    if (node->type == JSON_BOOL) { st_sb(buf, len, cap, node->bool_val ? "True" : "False"); return; }
    if (node->type == JSON_STRING) { st_repr_str(json_node_get_string(node), buf, len, cap); return; }
    if (node->type == JSON_NUMBER) { char *d = json_serialize(node); st_sb(buf, len, cap, d ? d : "0"); free(d); return; }
    if (node->type == JSON_ARRAY) {
        st_sb(buf, len, cap, "[");
        size_t idx = 0; const json_t *it; bool first = true;
        while ((it = json_array_get(node, idx++)) != NULL) {
            if (!first) st_sb(buf, len, cap, ", ");
            st_repr_into(it, buf, len, cap);
            first = false;
        }
        st_sb(buf, len, cap, "]");
        return;
    }
    /* object */
    st_sb(buf, len, cap, "{");
    size_t count = json_object_size(node);
    for (size_t i = 0; i < count; i++) {
        const char *key = json_object_get_key_at(node, i);
        const json_t *val = json_object_get_at(node, i);
        if (i) st_sb(buf, len, cap, ", ");
        st_repr_str(key, buf, len, cap);
        st_sb(buf, len, cap, ": ");
        st_repr_into(val, buf, len, cap);
    }
    st_sb(buf, len, cap, "}");
}

static char *st_py_repr(const json_t *node) {
    char *buf = NULL; size_t len = 0, cap = 0;
    st_sb(&buf, &len, &cap, "");
    st_repr_into(node, &buf, &len, &cap);
    return buf ? buf : strdup("None");
}

static bool st_is_multimodal(const json_t *value) {
    if (!value || value->type != JSON_OBJECT) return false;
    const json_t *flag = json_obj_get(value, "_multimodal");
    if (!flag || flag->type != JSON_BOOL || !flag->bool_val) return false;
    const json_t *content = json_obj_get(value, "content");
    return content && content->type == JSON_ARRAY;
}

char *st_is_multimodal_tool_result_json(const char *value_json) {
    json_t *root = value_json ? json_parse(value_json, NULL) : NULL;
    bool yes = st_is_multimodal(root);
    if (root) json_free(root);
    return strdup(yes ? "true" : "false");
}

char *st_multimodal_text_summary_json(const char *value_json) {
    json_t *root = value_json ? json_parse(value_json, NULL) : NULL;
    char *text = NULL;
    if (root && root->type == JSON_STRING) {
        const char *s = json_node_get_string(root);
        text = strdup(s ? s : "");
    } else if (st_is_multimodal(root)) {
        const json_t *summary = json_obj_get(root, "text_summary");
        bool truthy = summary && !(summary->type == JSON_STRING && (!summary->str_val || !*summary->str_val));
        if (summary && summary->type == JSON_NULL) truthy = false;
        if (truthy) {
            if (summary->type == JSON_STRING) text = strdup(json_node_get_string(summary));
            else { char *r = st_py_repr(summary); text = strdup(r ? r : ""); free(r); }
        } else {
            char *buf = NULL; size_t len = 0, cap = 0;
            st_sb(&buf, &len, &cap, "");
            const json_t *content = json_obj_get(root, "content");
            size_t idx = 0; const json_t *p; bool first = true;
            while (content && (p = json_array_get(content, idx++)) != NULL) {
                if (p->type != JSON_OBJECT) continue;
                const json_t *type_node = json_obj_get(p, "type");
                if (!type_node || type_node->type != JSON_STRING) continue;
                if (strcmp(json_node_get_string(type_node), "text") != 0) continue;
                const json_t *t = json_obj_get(p, "text");
                char *piece = NULL;
                if (t && t->type == JSON_STRING) piece = strdup(json_node_get_string(t));
                else { char *d = t ? json_dumps_default(t) : NULL; piece = strdup(d ? d : ""); free(d); }
                if (!first) st_sb(&buf, &len, &cap, "\n");
                st_sb(&buf, &len, &cap, piece ? piece : "");
                first = false;
                free(piece);
            }
            if (buf && *buf) text = buf;
            else { free(buf); text = strdup("[multimodal tool result]"); }
        }
    } else if (root) {
        char *d = json_dumps_default(root);
        text = strdup(d ? d : "");
        free(d);
    } else {
        text = strdup("");
    }
    json_t *out = json_string(text ? text : "");
    char *s = out ? json_serialize(out) : strdup("\"\"");
    if (out) json_free(out);
    free(text);
    if (root) json_free(root);
    return s ? s : strdup("\"\"");
}
