#ifndef SLERMES_PY_HELPERS_H
#define SLERMES_PY_HELPERS_H

/* slermes_py_helpers.h — canonical owners for the small helpers that were
 * copy-pasted into hundreds of port files (measured 2026-12-10 by the
 * clone census: ~540 truthiness clones, ~250 strdup clones, ~390
 * raise-spec clones). One implementation here; per-file names remain as
 * thin wrappers where callers or gates reference them.
 *
 * Semantics are Python's: truthiness of the JSON value, NULL-tolerant
 * string duplication, and the __raise__ envelope shape
 * {"__raise__": <type>, "message"|"msg": <text>} the twins build. */

#include <stdbool.h>
#include <stddef.h>

#include "slermes_json.h" /* json_t and helpers (json_object_size) */

#ifdef __cplusplus
extern "C" {
#endif

/* Python truthiness of a JSON value. */
int slermes_json_truthy(const json_t *v);

/* Copy of s; NULL input copies the empty string. */
char *slermes_strdup_or_empty(const char *s);

/* Copy of s; NULL input returns NULL. */
char *slermes_strdup(const char *s);

/* Copy of exactly n bytes of s, NUL-terminated. */
char *slermes_strndup_n(const char *s, size_t n);

/* {"__raise__": type, "message": message or ""} via json_set_hdr. */
json_t *slermes_raise_spec(const char *type, const char *message);

/* {"__raise__": type, "message": message or ""} via json_string nodes. */
json_t *slermes_raise_spec_s(const char *type, const char *message);

/* {"__raise__": cls, "msg": msg or ""} via json_string nodes. */
json_t *slermes_raise_spec_msg(const char *cls, const char *msg);

/* The __raise__ kind string, or "" when absent (NULL-safe). */
const char *slermes_raise_kind(const json_t *r);

/* The __raise__ kind string, or NULL when absent / not an object. */
const char *slermes_raise_kind_null(const json_t *r);

/* True when r is an object whose __raise__ value is a string. */
bool slermes_raised_string(const json_t *r);

/* True when r is an object containing a __raise__ key of any type. */
bool slermes_raised_present(const json_t *r);

/* malloc'd printf-style string; empty string on any failure. */
char *slermes_xsf(const char *fmt, ...);

/* va_list core of slermes_xsf (C11 callers cannot forward ...). */
char *slermes_xsfv(const char *fmt, va_list ap);

/* malloc'd printf-style string; NULL on any failure. */
char *slermes_xfmt(const char *fmt, ...);

/* va_list core of slermes_xfmt (C11 callers cannot forward ...). */
char *slermes_xfmtv(const char *fmt, va_list ap);

/* JSON number/bool -> double; 1 on conversion, 0 otherwise. */
int slermes_json_number(const json_t *v, double *out);

/* Hex digit value, or -1. */
int slermes_hexval(char c);

/* Python type name of a JSON value ("NoneType"/"bool"/"int"/"float"/...). */
const char *slermes_json_typename(const json_t *v);

#ifdef __cplusplus
}
#endif

#endif /* SLERMES_PY_HELPERS_H */
