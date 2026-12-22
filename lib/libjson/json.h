#ifndef LIBJSON_H
#define LIBJSON_H

/*
 * libjson.h — Standalone JSON parser/serializer for C.
 * Zero external dependencies. Recursive-descent parser.
 * Supersedes Python 'json' / 'jiter' / partially 'pydantic'.
 *
 * MIT License — WuBu Slermes Project
 * https://github.com/waefrebeorn/slermes
 *
 * Usage:
 *   json_t *doc = json_parse("{\"key\": \"value\"}", NULL);
 *   const char *v = json_get_string(doc, "key", "default");
 *   char *out = json_serialize(doc);
 *   json_free(doc);
 */

#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/* === Types === */
typedef enum {
    JSON_NULL,
    JSON_BOOL,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT,
} json_type_t;

typedef struct json_t json_t;

struct json_t {
    json_type_t type;
    bool        int_lit;
    union {
        bool        bool_val;
        double      num_val;
        char       *str_val;        /* owned */
        struct {
            json_t  **items;        /* array/object values */
            char    **keys;         /* object keys, NULL for arrays */
            size_t    count;
        } c;
    };
    /* Decoded byte length of str_val when type == JSON_STRING. A C string cannot carry U+0000, and json_parse
     * ACCEPTED \u0000 and stored it NUL-terminated, so any string holding a NUL was silently truncated the moment it
     * was re-serialised (measured: a diagnostic key "2\u0000E1\u0000..." echoed back as "2").
     *
     * APPENDED, never inserted: an object compiled against the older header reads `type` and the union at the same
     * offsets and stays correct. Inserting this field before the union shifted every member and turned a rebuilt
     * json.o against stale objects into an access violation (0xC0000005) reported as BUILD_FAIL. Nothing outside
     * lib/libjson/json.c allocates a json_t, so no old object can under-size an allocation either. */
    size_t str_len;
};

/* === Parser === */
json_t *json_parse(const char *input, char **error_msg);
json_t *json_parse_file(const char *path, char **error_msg);

/* === Builders === */
json_t *json_null(void);
json_t *json_bool(bool val);
json_t *json_number(double val);
json_t *json_number_int(double val);
json_t *json_string(const char *val);
json_t *json_string_n(const char *val, size_t len);
json_t *json_array(void);
json_t *json_object(void);

/* === Array ops === */
void    json_append(json_t *arr, json_t *item);
json_t *json_get(const json_t *arr, size_t index);
size_t  json_len(const json_t *arr);

/* === Object ops === */
void    json_set(json_t *obj, const char *key, json_t *val);
/* Remove a key from an object in place (Python dict.pop(key, None)).
 * Returns true when the key existed and was removed. No-op on arrays/others. */
bool    json_obj_del(json_t *obj, const char *key);
json_t *json_obj_get(const json_t *obj, const char *key);
const char *json_get_str(const json_t *obj, const char *key, const char *def);
double  json_get_num(const json_t *obj, const char *key, double def);
bool    json_get_bool(const json_t *obj, const char *key, bool def);
/* Set a string header/value on a JSON object (auto-wraps in json_string).
 * Mirrors json_set(obj, key, json_string(val)) but allocates the string node. */
static inline void json_set_hdr(json_t *obj, const char *key, const char *val) {
    if (!obj || !key || !val) return;
    json_set(obj, key, json_string(val));
}

/* Check if key exists in object */
static inline bool json_has(const json_t *obj, const char *key) {
    return obj && obj->type == JSON_OBJECT && json_obj_get(obj, key) != NULL;
}

/* === Serialization === */
char   *json_serialize(const json_t *node);
char   *json_serialize_pretty(const json_t *node, int indent);
char   *json_dumps_default(const json_t *node);   /* json.dumps() default: ", " / ": " separators, ensure_ascii */
char   *json_dumps_utf8(const json_t *node);      /* json.dumps(..., ensure_ascii=False): same separators, raw UTF-8 */
/* CPython repr(float) text: shortest round-tripping digits, repr's fixed/exp
 * switch (decpt <= -4 || decpt > 16) and ".0" on integral values. Use this
 * whenever a double has to appear in JSON that a Python twin will render, since
 * json_serialize's %.17g is not Python's text. Returns bytes written (0 on
 * error/overflow), never more than cap. */
int     json_float_repr(double v, char *buf, size_t cap);

/* === String escaping === */
/** Allocate a malloc'd JSON string literal (with surrounding double quotes)
 *  for the given input, escaping per JSON spec (", \, \n, \r, \t, <0x20).
 *  Caller frees. NULL input is treated as the empty string. */
char   *json_escape_string(const char *s);

/* === Copy / Free === */
json_t *json_copy(const json_t *node);
void    json_free(json_t *node);

/* === JSON Pointer (RFC 6901) === */
/** Traverse a JSON tree along a JSON Pointer path (e.g. "/foo/bar/0").
 *  Returns the referenced node, or NULL if path doesn't exist. */
json_t *json_pointer_get(const json_t *root, const char *path);

/* === Error handling === */
/* Check if last OOM occurred. libjson never calls exit(). */
bool    json_oom_occurred(void);

/* === JSON Schema Validation (draft-07 subset) === */
/** Validate a JSON value against a JSON Schema (draft-07 subset).
 *  Supports: type, properties, required, items, enum, minimum/maximum,
 *  minLength/maxLength, minItems/maxItems, description (ignored).
 *  schema: JSON Schema object.
 *  value: JSON value to validate.
 *  error_out: if non-NULL, set to malloc'd error message on failure (caller free).
 *  Returns true if valid, false if invalid. */
bool json_validate_schema(const json_t *schema, const json_t *value, char **error_out);

#ifdef __cplusplus
}
#endif

#endif /* LIBJSON_H */
