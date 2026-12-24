/*
 * swarm_ports_gateway.c — swarm-assigned pure-function ports for the gateway
 * subsystem (watercup gate batch "swarm_ports_gateway").
 *
 * Ports, one function per upstream Python function:
 *   gateway/hosted_rooms.py           delete_room_link_records
 *   gateway/pairing.py                _platform_uses_whatsapp_identity, _sync_allowlist_add
 *   gateway/platforms/webhook.py      _is_loopback_host
 *   gateway/run_media_append.py       _collect_history_media_paths
 *   gateway/session.py                sanitize_model_override
 *   gateway/channel_directory.py      _aliases_path, _directory_path, _build_from_sessions
 *   gateway/hosted_room_discussion.py _terminal_text, _truncate_utf8_text,
 *                                     _validated_events, _validate_turn_coordinates,
 *                                     _zero_based_int
 *
 * Every entry point takes `(const json_t *fx, char *err_out, size_t err_cap)`.
 *
 * Fixture convention: `fx` carries the call inputs — the named keys documented
 * at each function, or an "args" array, or (single-argument functions) the
 * value itself. Return value: malloc'd JSON text of the Python result ("null"
 * for None), freed by the caller. A Python `raise` leaves *err_out* =
 * "ErrorClass:message" and returns NULL (a twin prints `exc:<errbuf>`).
 *
 * Naming: `platform_uses_whatsapp_identity` is exported as
 * `cc1391_platform_uses_whatsapp_identity_json` because src/gateway/pairing.c
 * already defines the bare symbol (bool, C-string signature).
 *
 * Pure policy lives here; IO seams (SQLite session listing, the peer-route
 * repository, config .env writes, the plugin platform registry, the failure
 * vocabulary) are settable hooks with inert defaults, mirroring the repo's
 * seam convention.
 */

#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>
#include <ctype.h>
#include <stdint.h>
#include <math.h>

#include "slermes_json.h"
#include "slermes_py_helpers.h"
#include "slermes_home.h"

/* gateway/platforms/base.py BasePlatformAdapter.extract_media. The C port lives
 * in src/gateway/platforms/base_ext2.c; its header pulls the whole gateway type
 * graph, so the ABI-matched declaration is repeated here (same three fields, in
 * the same order, as base.h's gw_media_list_t). */
typedef struct {
    char **paths;
    bool *is_voice;
    size_t count;
} spgw_media_list_t;

extern spgw_media_list_t gw_extract_media(const char *content);
extern void gw_media_list_free(spgw_media_list_t *list);

/* ================================================================
 *  Shared helpers
 * ================================================================ */

static bool spgw_is_space(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

static char *spgw_dup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s);
    char *p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, s, n + 1);
    return p;
}

/* Python str.strip() over ASCII whitespace (plus the multi-byte spaces the
 * gateway fixtures actually carry). Caller frees. */
static char *spgw_strip(const char *s) {
    if (!s) return spgw_dup("");
    const char *b = s;
    while (*b && spgw_is_space((unsigned char)*b)) b++;
    size_t n = strlen(b);
    while (n > 0 && spgw_is_space((unsigned char)b[n - 1])) n--;
    char *p = (char *)malloc(n + 1);
    if (!p) return NULL;
    memcpy(p, b, n);
    p[n] = '\0';
    return p;
}

static void spgw_lower(char *s) {
    for (; s && *s; s++)
        if (*s >= 'A' && *s <= 'Z') *s = (char)(*s - 'A' + 'a');
}

static bool spgw_ieq(const char *a, const char *b) {
    if (!a || !b) return false;
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a, cb = (unsigned char)*b;
        if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
        if (ca != cb) return false;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int spgw_fail(char *errbuf, size_t errsz, const char *fmt, ...) {
    if (errbuf && errsz) {
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(errbuf, errsz, fmt, ap);
        va_end(ap);
    }
    return 0;
}

/* Codepoint count of a UTF-8 byte string (Python len(str)). */
static size_t spgw_utf8_cps(const char *s) {
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)s; p && *p; p++)
        if ((*p & 0xC0) != 0x80) n++;
    return n;
}

/* Byte offset of the longest prefix of `s` that ends on a codepoint boundary
 * and is at most `cap` bytes long (str.decode("utf-8", "ignore") of a cut). */
static size_t spgw_utf8_prefix(const char *s, size_t cap) {
    size_t len = strlen(s);
    if (cap >= len) return len;
    size_t i = 0, last_good = 0;
    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        size_t need = 1;
        if (c < 0x80) need = 1;
        else if ((c & 0xE0) == 0xC0) need = 2;
        else if ((c & 0xF0) == 0xE0) need = 3;
        else if ((c & 0xF8) == 0xF0) need = 4;
        else { /* invalid lead byte: "ignore" drops it */ i++; last_good = i; continue; }
        if (i + need > len) break;                 /* truncated tail sequence */
        if (i + need > cap) break;                 /* would cross the cut */
        i += need;
        last_good = i;
    }
    return last_good;
}

/* Python isinstance(value, int) over a parsed JSON value. */
static bool spgw_pyint(const json_t *v, long long *out) {
    if (!v || v->type != JSON_NUMBER) return false;
    if (!v->int_lit) return false;
    if (!(v->num_val == v->num_val)) return false;
    if (v->num_val >= 9.0e18 || v->num_val <= -9.0e18) return false;
    if (out) *out = (long long)v->num_val;
    return true;
}

/* Python str() of a JSON value. Caller frees. */
static char *spgw_pystr(const json_t *v);
/* Python repr() of a JSON value. Caller frees. */
static char *spgw_pyrepr(const json_t *v);

static char *spgw_num_str(const json_t *v) {
    char buf[64];
    long long iv;
    if (spgw_pyint(v, &iv)) {
        snprintf(buf, sizeof(buf), "%lld", iv);
        return spgw_dup(buf);
    }
    if (json_float_repr(v->num_val, buf, sizeof(buf)) > 0) return spgw_dup(buf);
    snprintf(buf, sizeof(buf), "%.17g", v->num_val);
    return spgw_dup(buf);
}

static char *spgw_pystr(const json_t *v) {
    if (!v) return spgw_dup("None");
    switch (v->type) {
    case JSON_NULL:   return spgw_dup("None");
    case JSON_BOOL:   return spgw_dup(v->bool_val ? "True" : "False");
    case JSON_NUMBER: return spgw_num_str(v);
    case JSON_STRING: return spgw_dup(v->str_val ? v->str_val : "");
    case JSON_ARRAY:
    case JSON_OBJECT: return spgw_pyrepr(v);
    default:          return spgw_dup("");
    }
}

static char *spgw_pykey_repr(const char *k) {
    size_t n = strlen(k ? k : "") * 4 + 3;
    char *out = (char *)malloc(n);
    if (!out) return NULL;
    size_t pos = 0;
    out[pos++] = '\'';
    for (const char *p = k ? k : ""; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '\'' || c == '\\') { out[pos++] = '\\'; out[pos++] = (char)c; }
        else if (c == '\n') { out[pos++] = '\\'; out[pos++] = 'n'; }
        else if (c == '\r') { out[pos++] = '\\'; out[pos++] = 'r'; }
        else if (c == '\t') { out[pos++] = '\\'; out[pos++] = 't'; }
        else out[pos++] = (char)c;
    }
    out[pos++] = '\'';
    out[pos] = '\0';
    return out;
}

static char *spgw_pystr_repr(const char *s) {
    size_t n = strlen(s ? s : "") * 4 + 3;
    char *out = (char *)malloc(n);
    if (!out) return NULL;
    size_t pos = 0;
    out[pos++] = '\'';
    for (const char *p = s ? s : ""; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '\'' || c == '\\') { out[pos++] = '\\'; out[pos++] = (char)c; }
        else if (c == '\n') { out[pos++] = '\\'; out[pos++] = 'n'; }
        else if (c == '\r') { out[pos++] = '\\'; out[pos++] = 'r'; }
        else if (c == '\t') { out[pos++] = '\\'; out[pos++] = 't'; }
        else out[pos++] = (char)c;
    }
    out[pos++] = '\'';
    out[pos] = '\0';
    return out;
}

static char *spgw_pyrepr(const json_t *v) {
    if (!v) return spgw_dup("None");
    switch (v->type) {
    case JSON_NULL:   return spgw_dup("None");
    case JSON_BOOL:   return spgw_dup(v->bool_val ? "True" : "False");
    case JSON_NUMBER: return spgw_num_str(v);
    case JSON_STRING: return spgw_pystr_repr(v->str_val);
    case JSON_ARRAY: {
        size_t cap = 16;
        char *out = (char *)malloc(cap);
        if (!out) return NULL;
        size_t pos = 0;
        out[pos++] = '[';
        out[pos] = '\0';
        for (size_t i = 0; i < v->c.count; i++) {
            char *item = spgw_pyrepr(v->c.items[i]);
            size_t need = pos + strlen(item ? item : "") + 4;
            if (need > cap) {
                while (cap < need) cap *= 2;
                char *grown = (char *)realloc(out, cap);
                if (!grown) { free(item); free(out); return NULL; }
                out = grown;
            }
            if (i) { out[pos++] = ','; out[pos++] = ' '; }
            if (item) { memcpy(out + pos, item, strlen(item)); pos += strlen(item); free(item); }
            out[pos] = '\0';
        }
        if (pos + 2 > cap) {
            char *grown = (char *)realloc(out, pos + 2);
            if (!grown) { free(out); return NULL; }
            out = grown;
        }
        out[pos++] = ']';
        out[pos] = '\0';
        return out;
    }
    case JSON_OBJECT: {
        size_t cap = 16;
        char *out = (char *)malloc(cap);
        if (!out) return NULL;
        size_t pos = 0;
        out[pos++] = '{';
        out[pos] = '\0';
        for (size_t i = 0; i < v->c.count; i++) {
            char *key = spgw_pykey_repr(v->c.keys ? v->c.keys[i] : "");
            char *val = spgw_pyrepr(v->c.items[i]);
            size_t need = pos + strlen(key ? key : "") + strlen(val ? val : "") + 8;
            if (need > cap) {
                while (cap < need) cap *= 2;
                char *grown = (char *)realloc(out, cap);
                if (!grown) { free(key); free(val); free(out); return NULL; }
                out = grown;
            }
            if (i) { out[pos++] = ','; out[pos++] = ' '; }
            if (key) { memcpy(out + pos, key, strlen(key)); pos += strlen(key); free(key); }
            out[pos++] = ':';
            out[pos++] = ' ';
            if (val) { memcpy(out + pos, val, strlen(val)); pos += strlen(val); free(val); }
            out[pos] = '\0';
        }
        if (pos + 2 > cap) {
            char *grown = (char *)realloc(out, pos + 2);
            if (!grown) { free(out); return NULL; }
            out = grown;
        }
        out[pos++] = '}';
        out[pos] = '\0';
        return out;
    }
    default: return spgw_dup("None");
    }
}

/* Python `str(value or "")`. Caller frees. */
static char *spgw_str_or_empty(const json_t *v) {
    if (!slermes_json_truthy(v)) return spgw_dup("");
    return spgw_pystr(v);
}

/* JSON structural equality (Python == over parsed JSON values; a missing key
 * reads as None, so absent == null). */
static bool spgw_json_eq(const json_t *a, const json_t *b) {
    if (!a && !b) return true;
    if (!a) return b->type == JSON_NULL;
    if (!b) return a->type == JSON_NULL;
    if (a->type != b->type) {
        /* Python 1 == 1.0 and True == 1; libjson keeps both as numbers/bools. */
        if ((a->type == JSON_NUMBER && b->type == JSON_BOOL) ||
            (a->type == JSON_BOOL && b->type == JSON_NUMBER)) {
            json_t tmp;
            memset(&tmp, 0, sizeof(tmp));
            tmp.type = JSON_NUMBER;
            tmp.num_val = (a->type == JSON_BOOL) ? (a->bool_val ? 1.0 : 0.0) : a->num_val;
            return spgw_json_eq(&tmp, a->type == JSON_BOOL ? b : a);
        }
        return false;
    }
    switch (a->type) {
    case JSON_NULL:   return true;
    case JSON_BOOL:   return a->bool_val == b->bool_val;
    case JSON_NUMBER: return a->num_val == b->num_val;
    case JSON_STRING: return strcmp(a->str_val ? a->str_val : "", b->str_val ? b->str_val : "") == 0;
    case JSON_ARRAY:
        if (a->c.count != b->c.count) return false;
        for (size_t i = 0; i < a->c.count; i++)
            if (!spgw_json_eq(a->c.items[i], b->c.items[i])) return false;
        return true;
    case JSON_OBJECT:
        if (a->c.count != b->c.count) return false;
        for (size_t i = 0; i < a->c.count; i++) {
            const char *k = a->c.keys ? a->c.keys[i] : "";
            if (!spgw_json_eq(a->c.items[i], json_obj_get(b, k))) return false;
        }
        return true;
    default: return false;
    }
}

/* fx argument access: "args" array, then named key(s), then fx itself for the
 * sole positional argument. */
static const json_t *spgw_arg(const json_t *fx, const char *k1, const char *k2, size_t idx) {
    if (!fx) return NULL;
    if (fx->type == JSON_OBJECT) {
        const json_t *args = json_obj_get(fx, "args");
        if (args && args->type == JSON_ARRAY) {
            const json_t *a = json_get(args, idx);
            return a ? a : NULL;
        }
        if (k1) {
            const json_t *v = json_obj_get(fx, k1);
            if (v) return v;
        }
        if (k2) {
            const json_t *v = json_obj_get(fx, k2);
            if (v) return v;
        }
        if (idx == 0) return fx;
        return NULL;
    }
    return idx == 0 ? fx : NULL;
}

/* json_dumps_default, never NULL ("null" for a missing node). */
static char *spgw_dump(const json_t *v) {
    if (!v) return spgw_dup("null");
    char *s = json_dumps_default(v);
    return s ? s : spgw_dup("null");
}

/* ================================================================
 *  gateway/hosted_rooms.py : delete_room_link_records
 * ================================================================ */

/* Seam: persistence/sqlite/gateway/hosted_room_peers.py
 * `delete_room_link_records(placement=..., room_id=...)`. The SQLite repository
 * is not part of the C tree; a binding installs the real deleter. */
typedef long long (*spgw_peer_links_delete_fn)(const json_t *placement, const char *room_id);
static spgw_peer_links_delete_fn g_spgw_peer_links_delete;

void slermes_hosted_room_peers_bind_delete_room_link_records(spgw_peer_links_delete_fn fn) {
    g_spgw_peer_links_delete = fn;
}

/* PoP: cc1349_delete_room_link_records_json @ gateway/hosted_rooms.py:delete_room_link_records */
/* fx = {"room_id": str, "placement": object, "deleted_room_link_rows"|"deleted": int?}
 * A fixture-supplied row count stands in for the repository's return value. */
char *cc1349_delete_room_link_records_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *room = spgw_arg(fx, "room_id", NULL, 0);
    if (!room || room->type != JSON_STRING || !room->str_val || !room->str_val[0]) {
        spgw_fail(errbuf, errsz, "HostedRoomError:room_id must be a non-empty string");
        return NULL;
    }
    const json_t *placement = spgw_arg(fx, "placement", NULL, 1);
    const json_t *injected = spgw_arg(fx, "deleted_room_link_rows", "deleted", 2);
    long long deleted = 0;
    if (injected) {
        if (!spgw_pyint(injected, &deleted)) {
            spgw_fail(errbuf, errsz, "TypeError:deleted room link rows must be an integer");
            return NULL;
        }
    } else if (g_spgw_peer_links_delete) {
        deleted = g_spgw_peer_links_delete(placement, room->str_val);
    }
    json_t *out = json_number_int((double)deleted);
    char *s = spgw_dump(out);
    json_free(out);
    return s;
}

/* ================================================================
 *  gateway/pairing.py : _platform_uses_whatsapp_identity
 * ================================================================ */

static int spgw_strip_lower_str(const json_t *v, char **out, char *errbuf, size_t errsz, const char *where) {
    if (!v || v->type == JSON_NULL) {
        *out = spgw_dup("");
        return 1;
    }
    if (v->type != JSON_STRING) {
        const char *tn = slermes_json_typename(v);
        spgw_fail(errbuf, errsz, "AttributeError:'%s' object has no attribute 'strip'", tn ? tn : "object");
        (void)where;
        return 0;
    }
    char *s = spgw_strip(v->str_val);
    if (!s) { spgw_fail(errbuf, errsz, "MemoryError:"); return 0; }
    spgw_lower(s);
    *out = s;
    return 1;
}

/* PoP: cc1391_platform_uses_whatsapp_identity_json @ gateway/pairing.py:_platform_uses_whatsapp_identity */
/* fx = {"platform": str|null} (or the platform string itself) -> bool.
 * True for Baileys WhatsApp and Meta Cloud — same phone/JID identity rules.
 * Named with the pairing code prefix: src/gateway/pairing.c already exports a
 * `bool platform_uses_whatsapp_identity(const char *)` name-parity wrapper, so
 * this fuller (strip + lower, JSON in/out) port must not redefine that symbol. */
char *cc1391_platform_uses_whatsapp_identity_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *p = spgw_arg(fx, "platform", "value", 0);
    char *norm = NULL;
    if (!spgw_strip_lower_str(p, &norm, errbuf, errsz, "platform")) return NULL;
    bool hit = strcmp(norm, "whatsapp") == 0 || strcmp(norm, "whatsapp_cloud") == 0;
    free(norm);
    json_t *out = json_bool(hit);
    char *s = spgw_dump(out);
    json_free(out);
    return s;
}

/* PoP: cc1391_sync_allowlist_add_json @ gateway/pairing.py:_sync_allowlist_add */
/* fx = {"platform": str, "user_id": any, "allowlist_env": str|null,
 *       "allowlist": str, "written_allowlist": str?}
 *
 * Python returns None; the observable effect is the env write, surfaced here as
 * {"env_var": str, "allowlist": "a,b"} on a write and null when the early
 * returns fire. `allowlist_env` / `allowlist` stand in for
 * `_allowlist_env_for_platform()` + `_read_allowlist_env()` (profile-scoped
 * secret read); a binding can install both. */
typedef const char *(*spgw_allowlist_env_fn)(const char *platform);
typedef const char *(*spgw_allowlist_read_fn)(const char *env_var);
typedef void (*spgw_allowlist_write_fn)(const char *env_var, const char *value);

static spgw_allowlist_env_fn g_spgw_allowlist_env;
static spgw_allowlist_read_fn g_spgw_allowlist_read;
static spgw_allowlist_write_fn g_spgw_allowlist_write;
static char *g_spgw_allowlist_last_env;
static char *g_spgw_allowlist_last_value;

void slermes_pairing_bind_allowlist_env(spgw_allowlist_env_fn fn) { g_spgw_allowlist_env = fn; }
void slermes_pairing_bind_allowlist_read(spgw_allowlist_read_fn fn) { g_spgw_allowlist_read = fn; }
void slermes_pairing_bind_allowlist_write(spgw_allowlist_write_fn fn) { g_spgw_allowlist_write = fn; }

static const char *spgw_allowlist_last_env(void) { return g_spgw_allowlist_last_env; }
static const char *spgw_allowlist_last_value(void) { return g_spgw_allowlist_last_value; }

static void spgw_allowlist_remember(const char *env_var, const char *value) {
    free(g_spgw_allowlist_last_env);
    free(g_spgw_allowlist_last_value);
    g_spgw_allowlist_last_env = spgw_dup(env_var ? env_var : "");
    g_spgw_allowlist_last_value = spgw_dup(value ? value : "");
}

char *cc1391_sync_allowlist_add_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *pl = spgw_arg(fx, "platform", NULL, 0);
    const json_t *uid = spgw_arg(fx, "user_id", NULL, 1);
    char *platform = NULL;
    if (!spgw_strip_lower_str(pl, &platform, errbuf, errsz, "platform")) return NULL;

    /* _allowlist_env_for_platform(): None when the platform has no allowlist env. */
    char *env_var = NULL;
    const json_t *ev = spgw_arg(fx, "allowlist_env", NULL, 2);
    if (ev && ev->type == JSON_STRING && ev->str_val && ev->str_val[0]) env_var = spgw_dup(ev->str_val);
    else if (g_spgw_allowlist_env) {
        const char *resolved = g_spgw_allowlist_env(platform);
        if (resolved && *resolved) env_var = spgw_dup(resolved);
    }
    if (!env_var) { free(platform); return spgw_dup("null"); }

    /* _read_allowlist_env(): stripped; empty means "not configured" -> no-op. */
    char *current = NULL;
    const json_t *al = spgw_arg(fx, "allowlist", NULL, 3);
    if (al && al->type == JSON_STRING) current = spgw_strip(al->str_val);
    else if (g_spgw_allowlist_read) {
        const char *raw = g_spgw_allowlist_read(env_var);
        current = spgw_strip(raw ? raw : "");
    } else {
        current = spgw_strip("");
    }
    if (!current) { free(env_var); free(platform); spgw_fail(errbuf, errsz, "MemoryError:"); return NULL; }
    if (!current[0]) { free(current); free(env_var); free(platform); return spgw_dup("null"); }

    /* _split_allowlist(): comma separated, stripped, non-empty. */
    char **ids = NULL;
    size_t nids = 0;
    {
        char *copy = spgw_dup(current);
        char *save = NULL;
        for (char *tok = strtok_r(copy, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            char *t = spgw_strip(tok);
            if (t && t[0]) {
                char **grown = (char **)realloc(ids, sizeof(char *) * (nids + 1));
                if (!grown) { free(t); break; }
                ids = grown;
                ids[nids++] = t;
            } else {
                free(t);
            }
        }
        free(copy);
    }

    char *user = spgw_str_or_empty(uid);
    bool present = false;
    for (size_t i = 0; i < nids; i++) {
        if (strcmp(ids[i], "*") == 0 || (user && strcmp(ids[i], user) == 0)) present = true;
    }
    if (present || !user || !user[0]) {
        for (size_t i = 0; i < nids; i++) free(ids[i]);
        free(ids);
        free(user);
        free(current);
        free(env_var);
        free(platform);
        /* `str(user_id)` of an empty/falsy value is "" and is never in ids. */
        return spgw_dup("null");
    }

    /* _write_allowlist_env(env_var, [*ids, str(user_id)]) */
    size_t cap = strlen(current) + strlen(user) + 4;
    char *value = (char *)malloc(cap);
    if (!value) { spgw_fail(errbuf, errsz, "MemoryError:"); return NULL; }
    value[0] = '\0';
    for (size_t i = 0; i < nids; i++) {
        if (i) strncat(value, ",", cap - strlen(value) - 1);
        strncat(value, ids[i], cap - strlen(value) - 1);
    }
    if (nids) strncat(value, ",", cap - strlen(value) - 1);
    strncat(value, user, cap - strlen(value) - 1);

    if (g_spgw_allowlist_write) g_spgw_allowlist_write(env_var, value);
    spgw_allowlist_remember(env_var, value);

    json_t *out = json_object();
    json_set(out, "env_var", json_string(env_var));
    json_set(out, "allowlist", json_string(value));
    char *s = spgw_dump(out);
    json_free(out);

    for (size_t i = 0; i < nids; i++) free(ids[i]);
    free(ids);
    free(user);
    free(value);
    free(current);
    free(env_var);
    free(platform);
    return s;
}

/* ================================================================
 *  gateway/platforms/webhook.py : _is_loopback_host
 * ================================================================ */

static const char *const SPGW_LOOPBACK_HOSTS[] = {
    "127.0.0.1", "localhost", "::1", "ip6-localhost", "ip6-loopback", NULL
};

/* PoP: cc1674_is_loopback_host_json @ gateway/platforms/webhook.py:_is_loopback_host */
/* fx = {"host": str|null} -> bool. Falsy host is non-loopback (a public default bind). */
char *cc1674_is_loopback_host_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *h = spgw_arg(fx, "host", "value", 0);
    bool result = false;
    if (slermes_json_truthy(h)) {
        char *norm = NULL;
        if (!spgw_strip_lower_str(h, &norm, errbuf, errsz, "host")) return NULL;
        for (size_t i = 0; SPGW_LOOPBACK_HOSTS[i]; i++) {
            if (strcmp(norm, SPGW_LOOPBACK_HOSTS[i]) == 0) { result = true; break; }
        }
        free(norm);
    }
    json_t *out = json_bool(result);
    char *s = spgw_dump(out);
    json_free(out);
    return s;
}

/* ================================================================
 *  gateway/run_media_append.py : _collect_history_media_paths
 * ================================================================ */

/* _JSON_MEDIA_TOOL_PATH_FIELDS: tool name -> path fields in priority order. */
static bool spgw_json_media_fields(const char *tool_name, const char *const **out, size_t *n) {
    static const char *const img[] = {"host_image", "image", "agent_visible_image", NULL};
    static const char *const vid[] = {"video", NULL};
    if (!tool_name) return false;
    if (strcmp(tool_name, "image_generate") == 0) { *out = img; *n = 3; return true; }
    if (strcmp(tool_name, "video_generate") == 0) { *out = vid; *n = 1; return true; }
    return false;
}

/* Non-empty path fields, in priority order, of a successful JSON-payload
 * producer result (Python _json_payload_media_paths). */
static json_t *spgw_json_payload_media_paths(const char *tool_name, const char *content) {
    json_t *paths = json_array();
    const char *const *fields = NULL;
    size_t nfields = 0;
    if (!spgw_json_media_fields(tool_name, &fields, &nfields)) return paths;
    if (!content) return paths;
    char *err = NULL;
    json_t *payload = json_parse(content, &err);
    free(err);
    if (!payload) return paths;
    if (payload->type != JSON_OBJECT || !slermes_json_truthy(json_obj_get(payload, "success"))) {
        json_free(payload);
        return paths;
    }
    for (size_t i = 0; i < nfields; i++) {
        const json_t *v = json_obj_get(payload, fields[i]);
        if (v && v->type == JSON_STRING && v->str_val && v->str_val[0])
            json_append(paths, json_string(v->str_val));
    }
    json_free(payload);
    return paths;
}

/* One of _MEDIA_EXTENSION's suffixes (case-insensitive, at the token end). */
static bool spgw_has_media_extension(const char *token) {
    static const char *const exts[] = {
        ".png", ".jpg", ".jpeg", ".gif", ".webp",
        ".mp4", ".mov", ".avi", ".mkv", ".webm", ".ogg", ".opus", ".mp3", ".wav", ".m4a",
        ".flac", ".epub", ".pdf", ".zip", ".rar", ".7z", ".doc", ".docx", ".xls", ".xlsx",
        ".ppt", ".pptx", ".txt", ".csv", ".apk", ".ipa", NULL
    };
    size_t len = strlen(token);
    for (size_t i = 0; exts[i]; i++) {
        size_t elen = strlen(exts[i]);
        if (len >= elen && spgw_ieq(token + len - elen, exts[i])) return true;
    }
    return false;
}

/* _ABS_PATH_PREFIX = (?:[A-Za-z]:[/\\]|/|~\/) */
static bool spgw_has_abs_prefix(const char *token) {
    if (!token || !*token) return false;
    if (token[0] == '/' ) return true;
    if (token[0] == '~' && token[1] == '/') return true;
    if (((token[0] >= 'A' && token[0] <= 'Z') || (token[0] >= 'a' && token[0] <= 'z')) &&
        token[1] == ':' && (token[2] == '/' || token[2] == '\\'))
        return true;
    return false;
}

/* Case-insensitive "MEDIA:" finder (the Python regex is IGNORECASE). */
static const char *spgw_find_media_tag(const char *hay) {
    for (const char *p = hay; p && *p; p++) {
        if (p[0] != 'M' && p[0] != 'm') continue;
        char head[7];
        size_t k = 0;
        for (; k < 6 && p[k]; k++) head[k] = p[k];
        head[k] = '\0';
        if (k == 6 && spgw_ieq(head, "MEDIA:")) return p;
    }
    return NULL;
}

/* _TOOL_MEDIA_RE.finditer(content) -> every MEDIA:<abs path with extension>. */
static json_t *spgw_tool_media_paths(const char *content) {
    json_t *hits = json_array();
    if (!content) return hits;
    const char *p = content;
    while ((p = spgw_find_media_tag(p)) != NULL) {
        const char *start = p + 6;
        const char *end = start;
        while (*end && !spgw_is_space((unsigned char)*end)) end++;   /* \S+ */
        size_t tok_len = (size_t)(end - start);
        if (tok_len > 0) {
            char *token = (char *)malloc(tok_len + 1);
            if (!token) break;
            memcpy(token, start, tok_len);
            token[tok_len] = '\0';
            if (spgw_has_abs_prefix(token) && spgw_has_media_extension(token)) {
                /* match.group(1).strip().rstrip('\",}') */
                char *trimmed = spgw_strip(token);
                size_t tlen = trimmed ? strlen(trimmed) : 0;
                while (tlen && (trimmed[tlen - 1] == '"' || trimmed[tlen - 1] == ',' || trimmed[tlen - 1] == '}'))
                    trimmed[--tlen] = '\0';
                if (trimmed && trimmed[0]) json_append(hits, json_string(trimmed));
                free(trimmed);
            }
            free(token);
        }
        p = (tok_len > 0) ? end : start;
    }
    return hits;
}

/* Deferred-producer unwrap: tools/deferral.TOOL_CALL_NAME bridge calls record the
 * producer under `function.arguments`; one entry means the whole call. */
static char *spgw_underlying_tool_name(const char *name, const json_t *arguments) {
    if (!name || strcmp(name, "tool_call") != 0) return spgw_dup(name ? name : "");
    json_t *args = NULL;
    if (arguments && arguments->type == JSON_STRING) {
        char *err = NULL;
        args = json_parse(arguments->str_val, &err);
        free(err);
    } else if (arguments) {
        args = json_copy(arguments);
    }
    if (!args || args->type != JSON_OBJECT) { if (args) json_free(args); return spgw_dup("tool_call"); }
    const json_t *single = json_obj_get(args, "tool_name");
    if (!single) single = json_obj_get(args, "name");
    char *result = NULL;
    if (single && single->type == JSON_STRING && single->str_val && single->str_val[0]) {
        result = spgw_dup(single->str_val);
    } else {
        const json_t *calls = json_obj_get(args, "calls");
        if (!calls) calls = json_obj_get(args, "tools");
        if (calls && calls->type == JSON_ARRAY && calls->c.count == 1) {
            const json_t *entry = calls->c.items[0];
            const json_t *n = entry && entry->type == JSON_OBJECT ? json_obj_get(entry, "name") : NULL;
            if (!n && entry && entry->type == JSON_OBJECT) n = json_obj_get(entry, "tool_name");
            if (n && n->type == JSON_STRING && n->str_val && n->str_val[0]) result = spgw_dup(n->str_val);
        }
    }
    json_free(args);
    return result ? result : spgw_dup("tool_call");
}

/* Sorted, de-duplicated path set -> JSON array of strings. Insertion is by full
 * string equality (Python set of str). */
typedef struct {
    char **items;
    size_t count;
} spgw_strset_t;

static void spgw_strset_add(spgw_strset_t *set, const char *s) {
    if (!s || !*s) return;
    for (size_t i = 0; i < set->count; i++)
        if (strcmp(set->items[i], s) == 0) return;
    char **grown = (char **)realloc(set->items, sizeof(char *) * (set->count + 1));
    if (!grown) return;
    set->items = grown;
    set->items[set->count++] = spgw_dup(s);
}

static void spgw_strset_free(spgw_strset_t *set) {
    for (size_t i = 0; i < set->count; i++) free(set->items[i]);
    free(set->items);
    set->items = NULL;
    set->count = 0;
}

static int spgw_cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* PoP: collect_history_media_paths @ gateway/run_media_append.py:_collect_history_media_paths */
/* fx = {"agent_history": [message, ...]} -> sorted JSON array (Python set, ordered
 * for determinism: dedupe is by exact path string). */
char *collect_history_media_paths(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *hist = spgw_arg(fx, "agent_history", "messages", 0);
    if (hist && hist->type != JSON_ARRAY) {
        spgw_fail(errbuf, errsz, "TypeError:agent_history must be a list");
        return NULL;
    }

    /* _tool_name_by_call_id(agent_history) */
    char **call_ids = NULL;
    char **names = NULL;
    size_t ncall = 0;
    for (size_t i = 0; hist && i < hist->c.count; i++) {
        const json_t *msg = hist->c.items[i];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        if (!role || role->type != JSON_STRING || strcmp(role->str_val, "assistant") != 0) continue;
        const json_t *calls = json_obj_get(msg, "tool_calls");
        if (!calls || calls->type != JSON_ARRAY) continue;
        for (size_t j = 0; j < calls->c.count; j++) {
            const json_t *call = calls->c.items[j];
            if (!call || call->type != JSON_OBJECT) continue;
            const json_t *id = json_obj_get(call, "id");
            if (!id) id = json_obj_get(call, "call_id");
            const json_t *fn = json_obj_get(call, "function");
            const json_t *nm = fn && fn->type == JSON_OBJECT ? json_obj_get(fn, "name") : NULL;
            if (!nm) nm = json_obj_get(call, "name");
            const json_t *argn = fn && fn->type == JSON_OBJECT ? json_obj_get(fn, "arguments") : NULL;
            const char *cid = (id && id->type == JSON_STRING && id->str_val) ? id->str_val : NULL;
            const char *raw_name = (nm && nm->type == JSON_STRING && nm->str_val) ? nm->str_val : NULL;
            if (!cid || !raw_name || !cid[0] || !raw_name[0]) continue;
            char *under = spgw_underlying_tool_name(raw_name, argn);
            char **gid = (char **)realloc(call_ids, sizeof(char *) * (ncall + 1));
            if (!gid) { free(under); break; }
            call_ids = gid;
            char **gnm = (char **)realloc(names, sizeof(char *) * (ncall + 1));
            if (!gnm) { free(under); break; }
            names = gnm;
            call_ids[ncall] = spgw_dup(cid);
            names[ncall] = under ? under : spgw_dup("");
            ncall++;
        }
    }

    spgw_strset_t paths;
    memset(&paths, 0, sizeof(paths));

    for (size_t i = 0; hist && i < hist->c.count; i++) {
        const json_t *msg = hist->c.items[i];
        if (!msg || msg->type != JSON_OBJECT) continue;
        const json_t *role = json_obj_get(msg, "role");
        const char *r = (role && role->type == JSON_STRING && role->str_val) ? role->str_val : "";
        bool is_assistant = strcmp(r, "assistant") == 0;
        bool is_toolish = strcmp(r, "tool") == 0 || strcmp(r, "function") == 0;
        if (!is_assistant && !is_toolish) continue;
        char *content = spgw_str_or_empty(json_obj_get(msg, "content"));
        if (!content) continue;

        if (!is_assistant) {
            const json_t *tid = json_obj_get(msg, "tool_call_id");
            if (!tid) tid = json_obj_get(msg, "call_id");
            char *cid = spgw_str_or_empty(tid);
            const char *tool_name = NULL;
            for (size_t k = 0; k < ncall; k++)
                if (strcmp(call_ids[k], cid ? cid : "") == 0) tool_name = names[k];
            const char *const *fields = NULL;
            size_t nfields = 0;
            if (spgw_json_media_fields(tool_name, &fields, &nfields)) {
                /* Structured-only rule: an echoed prompt path was never sent. */
                json_t *found = spgw_json_payload_media_paths(tool_name, content);
                if (found && found->type == JSON_ARRAY && found->c.count > 0) {
                    const json_t *first = found->c.items[0];
                    if (first && first->type == JSON_STRING) spgw_strset_add(&paths, first->str_val);
                }
                if (found) json_free(found);
                free(cid);
                free(content);
                continue;
            }
            free(cid);
        }

        if (spgw_find_media_tag(content)) {
            json_t *hits = spgw_tool_media_paths(content);
            for (size_t k = 0; hits && k < hits->c.count; k++)
                spgw_strset_add(&paths, hits->c.items[k]->str_val);
            if (hits) json_free(hits);
            /* The regex misses quoted/spaced paths extract_media accepts. */
            spgw_media_list_t media = gw_extract_media(content);
            for (size_t k = 0; k < media.count; k++)
                spgw_strset_add(&paths, media.paths[k]);
            gw_media_list_free(&media);
        }
        free(content);
    }

    for (size_t i = 0; i < ncall; i++) { free(call_ids[i]); free(names[i]); }
    free(call_ids);
    free(names);

    if (paths.count > 1) qsort(paths.items, paths.count, sizeof(char *), spgw_cmp_str);
    json_t *out = json_array();
    for (size_t i = 0; i < paths.count; i++) json_append(out, json_string(paths.items[i]));
    spgw_strset_free(&paths);
    char *s = spgw_dump(out);
    json_free(out);
    return s;
}

/* ================================================================
 *  gateway/session.py : sanitize_model_override
 * ================================================================ */

/* PERSISTABLE_MODEL_OVERRIDE_KEYS = ("model", "provider", "base_url") */
static const char *const SPGW_PERSISTABLE_MODEL_OVERRIDE_KEYS[] = {"model", "provider", "base_url", NULL};

/* PoP: cc1217_sanitize_model_override_json @ gateway/session.py:sanitize_model_override */
/* fx = {"override": object|null} (or the override object itself) -> object|null. */
char *cc1217_sanitize_model_override_json(const json_t *fx, char *errbuf, size_t errsz) {
    (void)errbuf; (void)errsz;
    const json_t *override = spgw_arg(fx, "override", "value", 0);
    if (!override || override->type != JSON_OBJECT) return spgw_dup("null");
    json_t *cleaned = json_object();
    for (size_t i = 0; i < override->c.count; i++) {
        const char *k = override->c.keys ? override->c.keys[i] : "";
        bool persistable = false;
        for (size_t j = 0; SPGW_PERSISTABLE_MODEL_OVERRIDE_KEYS[j]; j++)
            if (strcmp(k, SPGW_PERSISTABLE_MODEL_OVERRIDE_KEYS[j]) == 0) persistable = true;
        if (!persistable) continue;
        const json_t *v = override->c.items[i];
        if (!v || v->type == JSON_NULL) continue;                       /* v in (None, "") */
        if (v->type == JSON_STRING && (!v->str_val || !v->str_val[0])) continue;
        char *text = spgw_pystr(v);                                     /* str(v) */
        json_set(cleaned, k, json_string(text ? text : ""));
        free(text);
    }
    if (cleaned->c.count == 0) { json_free(cleaned); return spgw_dup("null"); }
    char *s = spgw_dump(cleaned);
    json_free(cleaned);
    return s;
}

/* ================================================================
 *  gateway/channel_directory.py : _aliases_path / _directory_path
 * ================================================================ */

/* Module-level overrides (Python CHANNEL_ALIASES_PATH / DIRECTORY_PATH). */
static char *g_spgw_channel_aliases_path;
static char *g_spgw_channel_directory_path;

void slermes_channel_directory_set_aliases_path(const char *path) {
    free(g_spgw_channel_aliases_path);
    g_spgw_channel_aliases_path = path ? spgw_dup(path) : NULL;
}

void slermes_channel_directory_set_directory_path(const char *path) {
    free(g_spgw_channel_directory_path);
    g_spgw_channel_directory_path = path ? spgw_dup(path) : NULL;
}

/* Python Path: "<home>/<name>". */
static char *spgw_join_home(const char *home, const char *name) {
    const char *base = (home && *home) ? home : slermes_home();
    if (!base) base = "";
    size_t n = strlen(base) + strlen(name) + 2;
    char *out = (char *)malloc(n);
    if (!out) return NULL;
    if (base[0] && (base[strlen(base) - 1] == '/' || base[strlen(base) - 1] == '\\'))
        snprintf(out, n, "%s%s", base, name);
    else
        snprintf(out, n, "%s/%s", base, name);
    return out;
}

static char *spgw_path_result(char *path) {
    json_t *out = json_string(path ? path : "");
    char *s = spgw_dump(out);
    json_free(out);
    free(path);
    return s;
}

/* PoP: _aliases_path @ gateway/channel_directory.py:_aliases_path */
/* fx = {"override": str|null, "home": str|null} -> path string. */
char *_aliases_path(const json_t *fx, char *errbuf, size_t errsz) {
    (void)errbuf; (void)errsz;
    const json_t *ov = spgw_arg(fx, "override", "aliases_path", 0);
    if (ov && ov->type == JSON_STRING && ov->str_val && ov->str_val[0])
        return spgw_path_result(spgw_dup(ov->str_val));
    if (g_spgw_channel_aliases_path && *g_spgw_channel_aliases_path)
        return spgw_path_result(spgw_dup(g_spgw_channel_aliases_path));
    const json_t *home = spgw_arg(fx, "home", NULL, 1);
    const char *hp = (home && home->type == JSON_STRING) ? home->str_val : NULL;
    return spgw_path_result(spgw_join_home(hp, "channel_aliases.json"));
}

/* PoP: _directory_path @ gateway/channel_directory.py:_directory_path */
char *_directory_path(const json_t *fx, char *errbuf, size_t errsz) {
    (void)errbuf; (void)errsz;
    const json_t *ov = spgw_arg(fx, "override", "directory_path", 0);
    if (ov && ov->type == JSON_STRING && ov->str_val && ov->str_val[0])
        return spgw_path_result(spgw_dup(ov->str_val));
    if (g_spgw_channel_directory_path && *g_spgw_channel_directory_path)
        return spgw_path_result(spgw_dup(g_spgw_channel_directory_path));
    const json_t *home = spgw_arg(fx, "home", NULL, 1);
    const char *hp = (home && home->type == JSON_STRING) ? home->str_val : NULL;
    return spgw_path_result(spgw_join_home(hp, "channel_directory.json"));
}

/* ================================================================
 *  gateway/channel_directory.py : _build_from_sessions
 * ================================================================ */

/* Seam: persistence_assembly state.db gateway-session listing
 * (store.sessions.list_gateway_sessions(platform=..., active_only=False) ->
 * [(origin, chat_type), ...]). Returns a JSON array of [origin, chat_type]
 * pairs, or NULL when no store is bound / the read raises. */
typedef json_t *(*spgw_sessions_db_fn)(const char *platform_name);
static spgw_sessions_db_fn g_spgw_sessions_db;

void slermes_channel_directory_bind_sessions_db(spgw_sessions_db_fn fn) { g_spgw_sessions_db = fn; }

/* _session_entry_id / _session_entry_name */
static char *spgw_session_entry_id(const json_t *origin) {
    const json_t *chat = origin && origin->type == JSON_OBJECT ? json_obj_get(origin, "chat_id") : NULL;
    if (!slermes_json_truthy(chat)) return NULL;
    char *cid = spgw_pystr(chat);
    const json_t *thread = json_obj_get(origin, "thread_id");
    char *tid = slermes_json_truthy(thread) ? spgw_pystr(thread) : NULL;
    if (!tid) return cid;
    size_t n = strlen(cid) + strlen(tid) + 2;
    char *out = (char *)malloc(n);
    if (!out) { free(cid); free(tid); return NULL; }
    snprintf(out, n, "%s:%s", cid, tid);
    free(cid);
    free(tid);
    return out;
}

static char *spgw_session_entry_name(const json_t *origin) {
    const json_t *chat_name = json_obj_get(origin, "chat_name");
    const json_t *user_name = json_obj_get(origin, "user_name");
    char *base = NULL;
    if (slermes_json_truthy(chat_name)) base = spgw_pystr(chat_name);
    else if (slermes_json_truthy(user_name)) base = spgw_pystr(user_name);
    else base = spgw_pystr(json_obj_get(origin, "chat_id"));
    const json_t *thread = json_obj_get(origin, "thread_id");
    if (!slermes_json_truthy(thread)) return base;
    const json_t *topic = json_obj_get(origin, "chat_topic");
    char *tail = NULL;
    if (slermes_json_truthy(topic)) {
        tail = spgw_pystr(topic);
    } else {
        char *tid = spgw_pystr(thread);
        size_t tn = strlen(tid) + 8;
        tail = (char *)malloc(tn);
        if (tail) snprintf(tail, tn, "topic %s", tid);
        free(tid);
    }
    size_t n = strlen(base ? base : "") + strlen(tail ? tail : "") + 4;
    char *out = (char *)malloc(n);
    if (out) snprintf(out, n, "%s / %s", base ? base : "", tail ? tail : "");
    free(base);
    free(tail);
    return out;
}

/* _entries_from_origins(): dedupe by entry id, `type` from chat_type. */
static json_t *spgw_entries_from_origins(const json_t *pairs) {
    json_t *entries = json_array();
    if (!pairs || pairs->type != JSON_ARRAY) return entries;
    for (size_t i = 0; i < pairs->c.count; i++) {
        const json_t *pair = pairs->c.items[i];
        const json_t *origin = pair;
        const json_t *chat_type = NULL;
        if (pair && pair->type == JSON_ARRAY && pair->c.count >= 1) {
            origin = pair->c.items[0];
            if (pair->c.count >= 2) chat_type = pair->c.items[1];
        }
        if (!origin || origin->type != JSON_OBJECT) continue;
        char *entry_id = spgw_session_entry_id(origin);
        if (!entry_id || !entry_id[0]) { free(entry_id); continue; }
        bool seen = false;
        for (size_t k = 0; k < entries->c.count; k++) {
            const char *have = json_get_str(entries->c.items[k], "id", "");
            if (strcmp(have, entry_id) == 0) { seen = true; break; }
        }
        if (seen) { free(entry_id); continue; }
        json_t *entry = json_object();
        json_set(entry, "id", json_string(entry_id));
        char *name = spgw_session_entry_name(origin);
        json_set(entry, "name", json_string(name ? name : ""));
        free(name);
        json_set(entry, "type", chat_type ? json_copy(chat_type) : json_string("dm"));
        const json_t *thread = json_obj_get(origin, "thread_id");
        json_set(entry, "thread_id", thread ? json_copy(thread) : json_null());
        json_append(entries, entry);
        free(entry_id);
    }
    return entries;
}

/* _read_json(path): utf-8-sig tolerant load. */
static json_t *spgw_read_json_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return NULL; }
    long size = ftell(fp);
    if (size < 0) { fclose(fp); return NULL; }
    rewind(fp);
    char *buf = (char *)malloc((size_t)size + 1);
    if (!buf) { fclose(fp); return NULL; }
    size_t got = fread(buf, 1, (size_t)size, fp);
    fclose(fp);
    buf[got] = '\0';
    const char *body = buf;
    if (got >= 3 && (unsigned char)body[0] == 0xEF && (unsigned char)body[1] == 0xBB &&
        (unsigned char)body[2] == 0xBF)
        body += 3;
    char *err = NULL;
    json_t *parsed = json_parse(body, &err);
    free(err);
    free(buf);
    return parsed;
}

/* PoP: cc2006_build_from_sessions_json @ gateway/channel_directory.py:_build_from_sessions */
/* fx = {"platform_name": str, "sessions": object?, "sessions_path": str?,
 *       "db_entries": [[origin, chat_type], ...]?} -> JSON array.
 *
 * state.db first (seam or fixture-supplied rows), sessions.json fallback. */
char *cc2006_build_from_sessions_json(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *pl = spgw_arg(fx, "platform_name", "platform", 0);
    if (!pl || pl->type != JSON_STRING || !pl->str_val) {
        spgw_fail(errbuf, errsz, "TypeError:platform_name must be a string");
        return NULL;
    }
    const char *platform = pl->str_val;

    json_t *entries = NULL;

    /* _build_from_sessions_db(platform_name) */
    const json_t *db_rows = spgw_arg(fx, "db_entries", "sessions_db", 1);
    if (db_rows) {
        entries = spgw_entries_from_origins(db_rows);
    } else if (g_spgw_sessions_db) {
        json_t *rows = g_spgw_sessions_db(platform);
        if (rows) {
            entries = spgw_entries_from_origins(rows);
            json_free(rows);
        }
    }
    if (!entries) entries = json_array();

    if (entries->c.count > 0) {
        char *s = spgw_dump(entries);
        json_free(entries);
        return s;
    }
    json_free(entries);

    /* _build_from_sessions_json(platform_name): sessions.json fallback. */
    json_t *sessions = NULL;
    const json_t *inline_sessions = spgw_arg(fx, "sessions", "sessions_json", 2);
    bool owns_sessions = false;
    if (inline_sessions && inline_sessions->type == JSON_OBJECT) {
        sessions = json_copy(inline_sessions);
        owns_sessions = true;
    } else {
        const json_t *spath = spgw_arg(fx, "sessions_path", NULL, 3);
        char *path = NULL;
        if (spath && spath->type == JSON_STRING && spath->str_val && spath->str_val[0]) {
            path = spgw_dup(spath->str_val);
        } else {
            char *dir = spgw_join_home(NULL, "sessions/sessions.json");
            path = dir;
        }
        if (path) {
            sessions = spgw_read_json_file(path);
            if (!sessions) { free(path); return spgw_dup("[]"); }
            owns_sessions = true;
            free(path);
        }
    }
    if (!sessions) return spgw_dup("[]");

    json_t *pairs = json_array();
    if (sessions->type == JSON_OBJECT) {
        for (size_t i = 0; i < sessions->c.count; i++) {
            const char *key = sessions->c.keys ? sessions->c.keys[i] : "";
            const json_t *session = sessions->c.items[i];
            if (key[0] == '_') continue;               /* metadata sentinels */
            if (!session || session->type != JSON_OBJECT) continue;
            const json_t *origin = json_obj_get(session, "origin");
            if (!origin || origin->type != JSON_OBJECT) origin = json_object();
            const json_t *op = json_obj_get(origin, "platform");
            if (!op || op->type != JSON_STRING || strcmp(op->str_val ? op->str_val : "", platform) != 0) {
                if (origin->c.count == 0) json_free((json_t *)origin);
                continue;
            }
            const json_t *chat_type = json_obj_get(session, "chat_type");
            json_t *pair = json_array();
            json_append(pair, json_copy(origin));
            json_append(pair, chat_type ? json_copy(chat_type) : json_string("dm"));
            json_append(pairs, pair);
            if (origin->c.count == 0) json_free((json_t *)origin);
        }
    }
    json_t *built = spgw_entries_from_origins(pairs);
    json_free(pairs);
    if (owns_sessions) json_free(sessions);

    char *s = spgw_dump(built);
    json_free(built);
    return s;
}

/* ================================================================
 *  gateway/hosted_room_discussion.py : _terminal_text
 * ================================================================ */

/* PoP: _terminal_text @ gateway/hosted_room_discussion.py:_terminal_text */
/* fx = {"result": any, "field": str, "fallback": str} -> str.
 *
 * A mapping result yields its `field`; for field == "error" it yields `text`
 * unless an error is actually present. */
char *_terminal_text(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *result = spgw_arg(fx, "result", "value", 0);
    const json_t *fieldv = spgw_arg(fx, "field", NULL, 1);
    const json_t *fallbackv = spgw_arg(fx, "fallback", "default", 2);
    if (!fieldv || fieldv->type != JSON_STRING) {
        spgw_fail(errbuf, errsz, "TypeError:_terminal_text() missing required keyword-only argument: 'field'");
        return NULL;
    }
    if (!fallbackv || fallbackv->type != JSON_STRING) {
        spgw_fail(errbuf, errsz, "TypeError:_terminal_text() missing required keyword-only argument: 'fallback'");
        return NULL;
    }
    const char *field = fieldv->str_val;
    if (result && result->type == JSON_OBJECT) {
        const json_t *picked = NULL;
        if (strcmp(field, "error") != 0) {
            picked = json_obj_get(result, field);
        } else {
            const json_t *err = json_obj_get(result, "error");
            picked = (err && err->type != JSON_NULL) ? err : json_obj_get(result, "text");
        }
        result = picked;
    }
    char *text = spgw_str_or_empty(result);
    char *trimmed = spgw_strip(text ? text : "");
    free(text);
    const char *out = (trimmed && trimmed[0]) ? trimmed : fallbackv->str_val;
    json_t *node = json_string(out ? out : "");
    char *s = spgw_dump(node);
    json_free(node);
    free(trimmed);
    return s;
}

/* ================================================================
 *  gateway/hosted_room_discussion.py : _truncate_utf8_text
 * ================================================================ */

/* PoP: _truncate_utf8_text @ gateway/hosted_room_discussion.py:_truncate_utf8_text */
/* fx = {"value": any, "max_bytes": int, "suffix": str} -> str.
 *
 * Cuts on a UTF-8 boundary ("ignore" drops only the incomplete trailing
 * sequence); an empty prefix degrades to the stripped suffix. */
char *_truncate_utf8_text(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *value = spgw_arg(fx, "value", "text", 0);
    const json_t *maxv = spgw_arg(fx, "max_bytes", NULL, 1);
    const json_t *suffixv = spgw_arg(fx, "suffix", NULL, 2);
    long long max_bytes = 0;
    if (!spgw_pyint(maxv, &max_bytes)) {
        spgw_fail(errbuf, errsz, "TypeError:max_bytes must be an integer");
        return NULL;
    }
    const char *suffix = (suffixv && suffixv->type == JSON_STRING) ? suffixv->str_val : "";
    char *text = spgw_str_or_empty(value);
    if (!text) { spgw_fail(errbuf, errsz, "MemoryError:"); return NULL; }
    if ((long long)strlen(text) <= max_bytes) {
        json_t *node = json_string(text);
        char *s = spgw_dump(node);
        json_free(node);
        free(text);
        return s;
    }
    long long budget = max_bytes - (long long)strlen(suffix);
    if (budget < 0) budget = 0;
    size_t cut = spgw_utf8_prefix(text, (size_t)budget);
    char *prefix = (char *)malloc(cut + 1);
    if (!prefix) { free(text); spgw_fail(errbuf, errsz, "MemoryError:"); return NULL; }
    memcpy(prefix, text, cut);
    prefix[cut] = '\0';

    char *out = NULL;
    if (prefix[0]) {
        size_t n = strlen(prefix) + strlen(suffix) + 1;
        out = (char *)malloc(n);
        if (out) snprintf(out, n, "%s%s", prefix, suffix);
    } else {
        out = spgw_strip(suffix);
    }
    json_t *node = json_string(out ? out : "");
    char *s = spgw_dump(node);
    json_free(node);
    free(out);
    free(prefix);
    free(text);
    return s;
}

/* ================================================================
 *  gateway/hosted_room_discussion.py : integer / identifier bounds
 * ================================================================ */

#define SPGW_MAX_IDENTIFIER_CHARS 128
#define SPGW_MAX_DISCUSSION_MEMBERS 6
#define SPGW_MAX_USER_TEXT_BYTES (64 * 1024)
#define SPGW_MAX_MEMBER_TEXT_BYTES (64 * 1024)

/* gateway/hosted_rooms_common.bounded_int(error=DiscussionValidationError) */
static int spgw_bounded_int(const json_t *v, const char *message, long long low, bool has_high,
                            long long high, long long *out, char *errbuf, size_t errsz) {
    long long x = 0;
    if (v && v->type == JSON_BOOL)
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s", message);
    if (!spgw_pyint(v, &x) || x < low || (has_high && x > high))
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s", message);
    *out = x;
    return 1;
}

/* gateway/hosted_rooms_common.identifier(error=DiscussionValidationError, max_chars=128) */
static bool spgw_identifier_shape(const char *s) {
    if (!s || !*s) return false;
    unsigned char c0 = (unsigned char)s[0];
    if (!((c0 >= 'A' && c0 <= 'Z') || (c0 >= 'a' && c0 <= 'z') || (c0 >= '0' && c0 <= '9'))) return false;
    for (const unsigned char *p = (const unsigned char *)s + 1; *p; p++) {
        if (!((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') ||
              *p == '.' || *p == '_' || *p == ':' || *p == '-'))
            return false;
    }
    return true;
}

static int spgw_identifier(const json_t *v, const char *label, char **out, char *errbuf, size_t errsz) {
    if (!v || v->type != JSON_STRING)
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s must be a string", label);
    char *s = spgw_strip(v->str_val);
    if (!s) return spgw_fail(errbuf, errsz, "MemoryError:");
    if (!s[0] || spgw_utf8_cps(s) > SPGW_MAX_IDENTIFIER_CHARS || !spgw_identifier_shape(s)) {
        free(s);
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:invalid %s", label);
    }
    *out = s;
    return 1;
}

/* PoP: _zero_based_int @ gateway/hosted_room_discussion.py:_zero_based_int */
/* fx = {"value": any, "label": str, "maximum": int} -> int. */
char *_zero_based_int(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *value = spgw_arg(fx, "value", NULL, 0);
    const json_t *labelv = spgw_arg(fx, "label", NULL, 1);
    const json_t *maxv = spgw_arg(fx, "maximum", NULL, 2);
    long long maximum = 0;
    if (!labelv || labelv->type != JSON_STRING) {
        spgw_fail(errbuf, errsz, "TypeError:_zero_based_int() missing required keyword-only argument: 'label'");
        return NULL;
    }
    if (!spgw_pyint(maxv, &maximum)) {
        spgw_fail(errbuf, errsz, "TypeError:_zero_based_int() missing required keyword-only argument: 'maximum'");
        return NULL;
    }
    char message[512];
    snprintf(message, sizeof(message), "%s must be an integer between 0 and %lld",
             labelv->str_val ? labelv->str_val : "", maximum);
    long long out = 0;
    if (!spgw_bounded_int(value, message, 0, true, maximum, &out, errbuf, errsz)) return NULL;
    json_t *node = json_number_int((double)out);
    char *s = spgw_dump(node);
    json_free(node);
    return s;
}

/* ================================================================
 *  gateway/hosted_room_discussion.py : room / roster helpers
 * ================================================================ */

static const json_t *spgw_room_members(const json_t *room) {
    const json_t *members = room && room->type == JSON_OBJECT ? json_obj_get(room, "members") : NULL;
    return (members && members->type == JSON_ARRAY) ? members : NULL;
}

static const json_t *spgw_member_by_id_norm(const json_t *room, const char *member_id) {
    const json_t *members = spgw_room_members(room);
    for (size_t i = 0; members && i < members->c.count; i++) {
        const json_t *m = members->c.items[i];
        const char *mid = m && m->type == JSON_OBJECT ? json_get_str(m, "member_id", "") : "";
        if (strcmp(mid, member_id) == 0) return m;
    }
    return NULL;
}

/* _member_by_id(room, value) */
static int spgw_member_by_id(const json_t *room, const json_t *value, char **member_id,
                             const json_t **member_out, char *errbuf, size_t errsz) {
    char *mid = NULL;
    if (!spgw_identifier(value, "member_id", &mid, errbuf, errsz)) return 0;
    const json_t *member = spgw_member_by_id_norm(room, mid);
    if (!member) {
        int rc = spgw_fail(errbuf, errsz, "DiscussionValidationError:unknown Discussion member '%s'", mid);
        free(mid);
        return rc;
    }
    if (member_id) *member_id = mid; else free(mid);
    if (member_out) *member_out = member;
    return 1;
}

static const char *spgw_member_profile(const json_t *member) {
    return member && member->type == JSON_OBJECT ? json_get_str(member, "profile", "") : "";
}

static const char *spgw_member_handle(const json_t *member) {
    return member && member->type == JSON_OBJECT ? json_get_str(member, "handle", "") : "";
}

static const char *spgw_member_display_name(const json_t *member) {
    return member && member->type == JSON_OBJECT ? json_get_str(member, "display_name", "") : "";
}

/* _peer_id(member): target.peer_id when the target kind is peer. */
static const char *spgw_peer_id(const json_t *member) {
    const json_t *target = member && member->type == JSON_OBJECT ? json_obj_get(member, "target") : NULL;
    if (!target || target->type != JSON_OBJECT) return NULL;
    const char *kind = json_get_str(target, "kind", "");
    if (strcmp(kind, "peer") != 0) return NULL;
    const json_t *peer = json_obj_get(target, "peer_id");
    return (peer && peer->type == JSON_STRING) ? peer->str_val : NULL;
}

/* PoP: spg-member-id accessor (member["member_id"]) */
static const char *spgw_member_id(const json_t *member) {
    return member && member->type == JSON_OBJECT ? json_get_str(member, "member_id", "") : "";
}

/* _member_actor(member, display_name=...) */
static json_t *spgw_member_actor(const json_t *member, bool display_name_field) {
    json_t *actor = json_object();
    json_set(actor, "kind", json_string("member"));
    json_set(actor, "id", json_string(spgw_member_id(member)));
    json_set(actor, "profile", json_string(spgw_member_profile(member)));
    const char *peer = spgw_peer_id(member);
    if (peer) json_set(actor, "connection_id", json_string(peer));
    const char *display = spgw_member_display_name(member);
    if (display_name_field && display && display[0]) json_set(actor, "display_name", json_string(display));
    return actor;
}

/* common.exact_fields(error=DiscussionValidationError) */
static int spgw_exact_fields(const json_t *value, const char *label, const char *const *req, size_t nreq,
                             const char *const *opt, size_t nopt, char *errbuf, size_t errsz) {
    if (!value || value->type != JSON_OBJECT)
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s must be an object", label);

    char missing[64][256];
    size_t nmis = 0;
    for (size_t i = 0; i < nreq; i++) {
        if (!json_obj_get(value, req[i]) && nmis < 64)
            snprintf(missing[nmis++], sizeof(missing[0]), "%s", req[i]);
    }
    if (nmis) {
        for (size_t i = 0; i + 1 < nmis; i++)
            for (size_t j = i + 1; j < nmis; j++)
                if (strcmp(missing[j], missing[i]) < 0) {
                    char tmp[256];
                    memcpy(tmp, missing[i], sizeof(tmp));
                    memcpy(missing[i], missing[j], sizeof(tmp));
                    memcpy(missing[j], tmp, sizeof(tmp));
                }
        char joined[4096];
        joined[0] = '\0';
        for (size_t i = 0; i < nmis; i++) {
            if (i) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
            strncat(joined, missing[i], sizeof(joined) - strlen(joined) - 1);
        }
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s is missing fields: %s", label, joined);
    }

    char unknown[64][256];
    size_t nunk = 0;
    for (size_t i = 0; i < value->c.count; i++) {
        const char *k = value->c.keys ? value->c.keys[i] : "";
        bool known = false;
        for (size_t j = 0; j < nreq; j++) if (strcmp(req[j], k) == 0) known = true;
        for (size_t j = 0; j < nopt; j++) if (strcmp(opt[j], k) == 0) known = true;
        if (!known && nunk < 64) snprintf(unknown[nunk++], sizeof(unknown[0]), "%s", k);
    }
    if (nunk) {
        for (size_t i = 0; i + 1 < nunk; i++)
            for (size_t j = i + 1; j < nunk; j++)
                if (strcmp(unknown[j], unknown[i]) < 0) {
                    char tmp[256];
                    memcpy(tmp, unknown[i], sizeof(tmp));
                    memcpy(unknown[i], unknown[j], sizeof(tmp));
                    memcpy(unknown[j], tmp, sizeof(tmp));
                }
        char joined[4096];
        joined[0] = '\0';
        for (size_t i = 0; i < nunk; i++) {
            if (i) strncat(joined, ", ", sizeof(joined) - strlen(joined) - 1);
            strncat(joined, unknown[i], sizeof(joined) - strlen(joined) - 1);
        }
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s has unknown fields: %s", label, joined);
    }
    return 1;
}

/* is_pass_text(value): blank or "(pass)" / "pass." silence. */
static bool spgw_is_pass_text(const char *value) {
    char *trimmed = spgw_strip(value ? value : "");
    if (!trimmed) return true;
    if (!trimmed[0]) { free(trimmed); return true; }
    size_t i = 0, n = strlen(trimmed);
    if (i < n && trimmed[i] == '(') i++;
    while (i < n && spgw_is_space((unsigned char)trimmed[i])) i++;
    if (n - i < 4) { free(trimmed); return false; }
    if (!spgw_ieq((char[]){trimmed[i], trimmed[i + 1], trimmed[i + 2], trimmed[i + 3], '\0'}, "pass")) {
        free(trimmed);
        return false;
    }
    i += 4;
    while (i < n && spgw_is_space((unsigned char)trimmed[i])) i++;
    if (i < n && trimmed[i] == ')') i++;
    if (i < n && trimmed[i] == '.') i++;
    bool ok = (i == n);
    free(trimmed);
    return ok;
}

/* ================================================================
 *  gateway/hosted_room_discussion.py : payload validators
 * ================================================================ */

/* _GATEWAY_EVENT_FIELDS / _TERMINAL_FIELDS key sets. */
static const char *const SPGW_COORDINATE_FIELDS[] = {
    "discussion_event_id", "member_id", "member_index", "round_index", "task_id", "thread_id", "turn_id", NULL
};

static bool spgw_kind_is_terminal(const char *kind) {
    return strcmp(kind, "turn.settled") == 0 || strcmp(kind, "turn.failed") == 0 ||
           strcmp(kind, "turn.cancelled") == 0 || strcmp(kind, "turn.deferred") == 0;
}

static bool spgw_kind_is_gateway(const char *kind) {
    return strcmp(kind, "room.activity") == 0 || strcmp(kind, "room.stop_requested") == 0;
}

/* _EPOCH_STAMPED_KINDS: terminal kinds, message.member, the three routing kinds
 * (gateway/hosted_room_lead.py, gateway/hosted_room_router.py) and the
 * room.activity / room.stop_requested pair — message.user is NOT stamped. */
static bool spgw_kind_is_epoch_stamped(const char *kind) {
    return strcmp(kind, "message.member") == 0 || spgw_kind_is_terminal(kind) || spgw_kind_is_gateway(kind) ||
           strcmp(kind, "room.assignment") == 0 || strcmp(kind, "room.routed") == 0 ||
           strcmp(kind, "room.continued") == 0;
}

/* _require_gateway_actor(actor, room, message) */
static int spgw_require_gateway_actor(const json_t *actor, const json_t *room, const char *message,
                                      char *errbuf, size_t errsz) {
    const char *kind = json_get_str(actor, "kind", "");
    const json_t *id = actor && actor->type == JSON_OBJECT ? json_obj_get(actor, "id") : NULL;
    const json_t *gid = room && room->type == JSON_OBJECT ? json_obj_get(room, "authority_gateway_id") : NULL;
    if (strcmp(kind, "gateway") != 0 || !spgw_json_eq(id, gid))
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:%s", message);
    return 1;
}

/* _validate_turn_coordinates(payload, room) */
static int spgw_validate_turn_coordinates(const json_t *payload, const json_t *room,
                                          char *errbuf, size_t errsz) {
    if (!payload || payload->type != JSON_OBJECT)
        return spgw_fail(errbuf, errsz, "DiscussionValidationError:payload must be an object");
    if (!spgw_member_by_id(room, json_obj_get(payload, "member_id"), NULL, NULL, errbuf, errsz)) return 0;
    char message[512];
    snprintf(message, sizeof(message), "member_index must be an integer between 0 and %d",
             SPGW_MAX_DISCUSSION_MEMBERS - 1);
    long long scratch = 0;
    if (!spgw_bounded_int(json_obj_get(payload, "member_index"), message, 0, true,
                          SPGW_MAX_DISCUSSION_MEMBERS - 1, &scratch, errbuf, errsz))
        return 0;
    /* Lowering the scheduling budget must not invalidate higher published rounds. */
    if (!spgw_bounded_int(json_obj_get(payload, "round_index"),
                          "round_index must be a non-negative integer", 0, false, 0, &scratch, errbuf, errsz))
        return 0;
    static const char *const fields[] = {"thread_id", "task_id", "turn_id", "discussion_event_id", NULL};
    for (size_t i = 0; fields[i]; i++) {
        char *id = NULL;
        if (!spgw_identifier(json_obj_get(payload, fields[i]), fields[i], &id, errbuf, errsz)) return 0;
        free(id);
    }
    return 1;
}

/* _validate_user_event(kind, payload, actor, room) -> normalized payload */
static json_t *spgw_validate_user_event(const json_t *payload, const json_t *actor, char *errbuf, size_t errsz) {
    static const char *const req[] = {"text", "thread_id"};
    static const char *const opt[] = {"attachments"};
    if (!spgw_exact_fields(payload, "user payload", req, 2, opt, 1, errbuf, errsz)) return NULL;
    json_t *normalized = json_object();
    char *thread = NULL;
    if (!spgw_identifier(json_obj_get(payload, "thread_id"), "thread_id", &thread, errbuf, errsz)) {
        json_free(normalized);
        return NULL;
    }
    json_set(normalized, "thread_id", json_string(thread ? thread : ""));
    free(thread);
    const json_t *attachments = json_obj_get(payload, "attachments");
    if (attachments) {
        if (attachments->type != JSON_ARRAY) {
            json_free(normalized);
            spgw_fail(errbuf, errsz, "DiscussionValidationError:attachments must be a list");
            return NULL;
        }
        json_set(normalized, "attachments", json_copy(attachments));
    }
    const json_t *textv = json_obj_get(payload, "text");
    if (!textv || textv->type != JSON_STRING || spgw_utf8_cps(textv->str_val ? textv->str_val : "") > SPGW_MAX_USER_TEXT_BYTES ||
        strlen(textv->str_val ? textv->str_val : "") > (size_t)SPGW_MAX_USER_TEXT_BYTES) {
        json_free(normalized);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:user payload text must be a bounded string");
        return NULL;
    }
    char *trimmed = spgw_strip(textv->str_val);
    if ((!trimmed || !trimmed[0]) && !json_obj_get(normalized, "attachments")) {
        free(trimmed);
        json_free(normalized);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:user payload must contain text or attachments");
        return NULL;
    }
    json_set(normalized, "text", json_string(trimmed ? trimmed : ""));
    free(trimmed);
    if (strcmp(json_get_str(actor, "kind", ""), "user") != 0) {
        json_free(normalized);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:message.user requires a user actor");
        return NULL;
    }
    return normalized;
}

/* _validate_member_message(kind, payload, actor, room) -> payload */
static json_t *spgw_validate_member_message(const json_t *payload, const json_t *actor, const json_t *room,
                                            char *errbuf, size_t errsz) {
    static const char *const opt[] = {"attachments", "recipient_member_ids"};
    /* _MEMBER_MESSAGE_FIELDS = _TURN_COORDINATE_FIELDS | {"text"} */
    const char *req[10];
    size_t nreq = 0;
    for (size_t i = 0; SPGW_COORDINATE_FIELDS[i]; i++) req[nreq++] = SPGW_COORDINATE_FIELDS[i];
    req[nreq++] = "text";
    if (!spgw_exact_fields(payload, "message.member payload", req, nreq, opt, 2, errbuf, errsz))
        return NULL;
    json_t *out = json_copy(payload);
    if (!out) { spgw_fail(errbuf, errsz, "MemoryError:"); return NULL; }

    const json_t *attachments = json_obj_get(payload, "attachments");
    if (attachments) {
        if (attachments->type != JSON_ARRAY) {
            json_free(out);
            spgw_fail(errbuf, errsz, "DiscussionValidationError:attachments must be a list");
            return NULL;
        }
        json_set(out, "attachments", json_copy(attachments));
    }

    const json_t *recipients = json_obj_get(payload, "recipient_member_ids");
    if (recipients) {
        if (recipients->type != JSON_ARRAY || recipients->c.count == 0) {
            json_free(out);
            spgw_fail(errbuf, errsz,
                      "DiscussionValidationError:recipient_member_ids must be a non-empty list");
            return NULL;
        }
        json_t *resolved = json_array();
        for (size_t i = 0; i < recipients->c.count; i++) {
            char *rid = NULL;
            if (!spgw_member_by_id(room, recipients->c.items[i], &rid, NULL, errbuf, errsz)) {
                json_free(resolved);
                json_free(out);
                return NULL;
            }
            for (size_t k = 0; k < resolved->c.count; k++) {
                if (strcmp(json_get_str(resolved->c.items[k], "", ""), rid) == 0) { /* never matches */ }
                const char *have = resolved->c.items[k]->str_val ? resolved->c.items[k]->str_val : "";
                if (strcmp(have, rid) == 0) {
                    free(rid);
                    json_free(resolved);
                    json_free(out);
                    spgw_fail(errbuf, errsz, "DiscussionValidationError:recipient_member_ids must be unique");
                    return NULL;
                }
            }
            json_append(resolved, json_string(rid));
            free(rid);
        }
        json_set(out, "recipient_member_ids", resolved);
    }

    if (!spgw_validate_turn_coordinates(payload, room, errbuf, errsz)) { json_free(out); return NULL; }

    const json_t *textv = json_obj_get(payload, "text");
    if (!textv || textv->type != JSON_STRING) {
        json_free(out);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:message.member text must be a non-pass string");
        return NULL;
    }
    char *trimmed = spgw_strip(textv->str_val ? textv->str_val : "");
    bool bad = !trimmed || !trimmed[0] || spgw_is_pass_text(trimmed);
    free(trimmed);
    if (bad) {
        json_free(out);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:message.member text must be a non-pass string");
        return NULL;
    }

    const json_t *member = NULL;
    if (!spgw_member_by_id(room, json_obj_get(payload, "member_id"), NULL, &member, errbuf, errsz)) {
        json_free(out);
        return NULL;
    }
    /* expected = {**_member_actor(member, display_name=False), "connection_id": _peer_id(member)} */
    json_t *expected = spgw_member_actor(member, false);
    const char *peer = spgw_peer_id(member);
    json_set(expected, "connection_id", peer ? json_string(peer) : json_null());
    bool mismatch = false;
    for (size_t i = 0; i < expected->c.count; i++) {
        const char *k = expected->c.keys[i];
        const json_t *want = expected->c.items[i];
        const json_t *have = json_obj_get(actor, k);
        if (!spgw_json_eq(want, have)) mismatch = true;
    }
    json_free(expected);
    if (mismatch) {
        json_free(out);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:message.member actor does not match roster");
        return NULL;
    }
    return out;
}

/* Field sets for terminal events: coordinates + seen_through_seq + per-kind extras. */
static const char *const SPGW_SETTLED_EXTRA[] = {"message_event_id", "passed", NULL};
static const char *const SPGW_FAILED_EXTRA[] = {"error", NULL};
static const char *const SPGW_CANCELLED_EXTRA[] = {"reason", NULL};
static const char *const SPGW_DEFERRED_EXTRA[] = {"execution_generation", "reason", NULL};

static json_t *spgw_validate_terminal_event(const char *kind, const json_t *payload, const json_t *actor,
                                            const json_t *room, char *errbuf, size_t errsz) {
    const char *const *extra = SPGW_SETTLED_EXTRA;
    if (strcmp(kind, "turn.failed") == 0) extra = SPGW_FAILED_EXTRA;
    else if (strcmp(kind, "turn.cancelled") == 0) extra = SPGW_CANCELLED_EXTRA;
    else if (strcmp(kind, "turn.deferred") == 0) extra = SPGW_DEFERRED_EXTRA;

    const char *req[10];
    size_t nreq = 0;
    for (size_t i = 0; SPGW_COORDINATE_FIELDS[i]; i++) req[nreq++] = SPGW_COORDINATE_FIELDS[i];
    req[nreq++] = "seen_through_seq";
    for (size_t i = 0; extra[i]; i++) req[nreq++] = extra[i];

    static const char *const failed_optional[] = {"reason_code"};
    const char *const *opt = NULL;
    size_t nopt = 0;
    if (strcmp(kind, "turn.failed") == 0) { opt = failed_optional; nopt = 1; }

    char label[128];
    snprintf(label, sizeof(label), "%s payload", kind);
    if (!spgw_exact_fields(payload, label, req, nreq, opt, nopt, errbuf, errsz)) return NULL;
    if (!spgw_validate_turn_coordinates(payload, room, errbuf, errsz)) return NULL;

    long long seen = 0;
    char message[256];
    snprintf(message, sizeof(message), "seen_through_seq must be a positive integer");
    if (!spgw_bounded_int(json_obj_get(payload, "seen_through_seq"), message, 1, false, 0, &seen, errbuf, errsz))
        return NULL;

    if (json_obj_get(actor, "connection_id") && json_obj_get(actor, "connection_id")->type != JSON_NULL) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:%s requires a gateway actor", kind);
        return NULL;
    }
    char gw_message[128];
    snprintf(gw_message, sizeof(gw_message), "%s requires a gateway actor", kind);
    if (!spgw_require_gateway_actor(actor, room, gw_message, errbuf, errsz)) return NULL;

    if (strcmp(kind, "turn.settled") == 0) {
        const json_t *passed = json_obj_get(payload, "passed");
        if (!passed || passed->type != JSON_BOOL) {
            spgw_fail(errbuf, errsz, "DiscussionValidationError:turn.settled passed must be a boolean");
            return NULL;
        }
        const json_t *mid = json_obj_get(payload, "message_event_id");
        if (!passed->bool_val) {
            char *id = NULL;
            if (!spgw_identifier(mid, "message_event_id", &id, errbuf, errsz)) return NULL;
            free(id);
        } else if (mid && mid->type != JSON_NULL) {
            spgw_fail(errbuf, errsz,
                      "DiscussionValidationError:a passed turn cannot reference a member message");
            return NULL;
        }
        return json_copy(payload);
    }

    const char *field = strcmp(kind, "turn.failed") == 0 ? "error" : "reason";
    const json_t *fv = json_obj_get(payload, field);
    if (!fv || fv->type != JSON_STRING) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:%s %s must be non-empty", kind, field);
        return NULL;
    }
    char *trimmed = spgw_strip(fv->str_val ? fv->str_val : "");
    bool empty = !trimmed || !trimmed[0];
    free(trimmed);
    if (empty) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:%s %s must be non-empty", kind, field);
        return NULL;
    }

    if (strcmp(kind, "turn.deferred") == 0) {
        long long generation = 0;
        if (!spgw_bounded_int(json_obj_get(payload, "execution_generation"),
                              "execution_generation must be a positive integer", 1, false, 0,
                              &generation, errbuf, errsz))
            return NULL;
    }
    if (strcmp(kind, "turn.failed") == 0) {
        const json_t *rc = json_obj_get(payload, "reason_code");
        if (rc) {
            /* bots.failure_reasons.ALL_REASONS is a Python-side vocabulary; the
             * seam below decides membership. */
            extern bool slermes_failure_reason_known(const char *reason);
            const char *code = (rc->type == JSON_STRING) ? rc->str_val : "";
            if (!slermes_failure_reason_known(code ? code : "")) {
                spgw_fail(errbuf, errsz,
                          "DiscussionValidationError:turn.failed reason_code must use the shared failure vocabulary");
                return NULL;
            }
        }
    }
    return json_copy(payload);
}

static json_t *spgw_validate_gateway_event(const char *kind, const json_t *payload, const json_t *actor,
                                           const json_t *room, char *errbuf, size_t errsz) {
    char label[128];
    snprintf(label, sizeof(label), "%s payload", kind);
    if (strcmp(kind, "room.activity") == 0) {
        static const char *const req[] = {"status", "reason_code", "thread_id", "discussion_event_id"};
        if (!spgw_exact_fields(payload, label, req, 4, NULL, 0, errbuf, errsz)) return NULL;
        const char *status = json_get_str(payload, "status", "");
        if (strcmp(status, "settled") != 0 && strcmp(status, "bounded") != 0) {
            spgw_fail(errbuf, errsz, "DiscussionValidationError:invalid room.activity status");
            return NULL;
        }
        static const char *const id_fields[] = {"reason_code", "thread_id", "discussion_event_id", NULL};
        for (size_t i = 0; id_fields[i]; i++) {
            char *id = NULL;
            if (!spgw_identifier(json_obj_get(payload, id_fields[i]), id_fields[i], &id, errbuf, errsz)) return NULL;
            free(id);
        }
    } else {
        static const char *const req[] = {"cancel_id"};
        if (!spgw_exact_fields(payload, label, req, 1, NULL, 0, errbuf, errsz)) return NULL;
        char *id = NULL;
        if (!spgw_identifier(json_obj_get(payload, "cancel_id"), "cancel_id", &id, errbuf, errsz)) return NULL;
        free(id);
    }
    char message[128];
    snprintf(message, sizeof(message), "%s requires the room gateway", kind);
    if (!spgw_require_gateway_actor(actor, room, message, errbuf, errsz)) return NULL;
    return json_copy(payload);
}

/* PoP: _validate_turn_coordinates @ gateway/hosted_room_discussion.py:_validate_turn_coordinates */
/* fx = {"payload": object, "room": object} -> null. */
char *_validate_turn_coordinates(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *payload = spgw_arg(fx, "payload", "value", 0);
    const json_t *room = spgw_arg(fx, "room", NULL, 1);
    if (!spgw_validate_turn_coordinates(payload, room, errbuf, errsz)) return NULL;
    return spgw_dup("null");
}

/* _validate_event(raw, room=room, previous_seq=n) -> _ValidatedEvent dict */
static json_t *spgw_validate_event(const json_t *raw, const json_t *room, long long previous_seq,
                                   char *errbuf, size_t errsz) {
    if (!raw || raw->type != JSON_OBJECT) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:room event must be an object");
        return NULL;
    }
    if (!spgw_json_eq(json_obj_get(raw, "room_id"), json_obj_get(room, "room_id"))) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:room event belongs to a different room");
        return NULL;
    }
    long long seq = 0;
    if (!spgw_bounded_int(json_obj_get(raw, "seq"), "event seq must be a positive integer", 1, false, 0,
                          &seq, errbuf, errsz))
        return NULL;
    if (seq <= previous_seq) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:room events must be in strict sequence order");
        return NULL;
    }
    char *event_id = NULL;
    if (!spgw_identifier(json_obj_get(raw, "event_id"), "event_id", &event_id, errbuf, errsz)) return NULL;

    const json_t *kindv = json_obj_get(raw, "kind");
    const json_t *actor = json_obj_get(raw, "actor");
    const json_t *payload = json_obj_get(raw, "payload");
    if (!kindv || kindv->type != JSON_STRING) {
        free(event_id);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:event kind must be a string");
        return NULL;
    }
    if (!actor || actor->type != JSON_OBJECT) {
        free(event_id);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:event actor must be an object");
        return NULL;
    }
    if (!payload || payload->type != JSON_OBJECT) {
        free(event_id);
        spgw_fail(errbuf, errsz, "DiscussionValidationError:event payload must be an object");
        return NULL;
    }
    const char *kind = kindv->str_val ? kindv->str_val : "";

    if (spgw_kind_is_epoch_stamped(kind)) {
        if (!spgw_json_eq(json_obj_get(raw, "authority_epoch"), json_obj_get(room, "authority_epoch"))) {
            free(event_id);
            spgw_fail(errbuf, errsz, "DiscussionValidationError:%s authority epoch does not match the room", kind);
            return NULL;
        }
    }

    /* History may name a profile since removed from the room. */
    const json_t *historical = json_obj_get(raw, "_historical_members");
    json_t *room_eff = NULL;
    if (historical && historical->type == JSON_ARRAY) {
        room_eff = json_copy(room);
        if (room_eff) json_set(room_eff, "members", json_copy(historical));
    }
    const json_t *use_room = room_eff ? room_eff : room;

    json_t *validated_payload = NULL;
    if (strcmp(kind, "message.user") == 0) {
        validated_payload = spgw_validate_user_event(payload, actor, errbuf, errsz);
    } else if (strcmp(kind, "message.member") == 0) {
        validated_payload = spgw_validate_member_message(payload, actor, use_room, errbuf, errsz);
    } else if (spgw_kind_is_terminal(kind)) {
        validated_payload = spgw_validate_terminal_event(kind, payload, actor, use_room, errbuf, errsz);
    } else if (spgw_kind_is_gateway(kind)) {
        validated_payload = spgw_validate_gateway_event(kind, payload, actor, use_room, errbuf, errsz);
    } else {
        /* lead/assignment, routed and continued events validate in their own
         * modules (hosted_room_lead / hosted_room_router): payload passes through. */
        validated_payload = json_copy(payload);
    }
    if (!validated_payload) {
        free(event_id);
        if (room_eff) json_free(room_eff);
        return NULL;
    }

    json_t *member_handle = json_null();
    if (strcmp(kind, "message.member") == 0) {
        const json_t *member = NULL;
        char *mid = NULL;
        if (!spgw_member_by_id(use_room, json_obj_get(validated_payload, "member_id"), &mid, &member,
                               errbuf, errsz)) {
            free(event_id);
            free(mid);
            json_free(validated_payload);
            if (room_eff) json_free(room_eff);
            return NULL;
        }
        free(mid);
        member_handle = json_string(spgw_member_handle(member));
    }

    json_t *out = json_object();
    json_set(out, "raw", json_copy(raw));
    json_set(out, "seq", json_number_int((double)seq));
    json_set(out, "event_id", json_string(event_id));
    json_set(out, "kind", json_string(kind));
    json_set(out, "actor", json_copy(actor));
    json_set(out, "payload", validated_payload);
    json_set(out, "member_handle", member_handle);

    free(event_id);
    if (room_eff) json_free(room_eff);
    return out;
}

/* PoP: _validated_events @ gateway/hosted_room_discussion.py:_validated_events */
/* fx = {"events": [raw, ...], "room": object} -> array of validated events. */
char *_validated_events(const json_t *fx, char *errbuf, size_t errsz) {
    const json_t *events = spgw_arg(fx, "events", "value", 0);
    const json_t *room = spgw_arg(fx, "room", NULL, 1);
    if (!events || events->type != JSON_ARRAY) {
        spgw_fail(errbuf, errsz, "DiscussionValidationError:events must be a list");
        return NULL;
    }
    json_t *validated = json_array();
    json_t *event_ids = json_array();
    long long previous_seq = 0;
    for (size_t i = 0; i < events->c.count; i++) {
        json_t *event = spgw_validate_event(events->c.items[i], room, previous_seq, errbuf, errsz);
        if (!event) {
            json_free(validated);
            json_free(event_ids);
            return NULL;
        }
        const char *eid = json_get_str(event, "event_id", "");
        for (size_t k = 0; k < event_ids->c.count; k++) {
            const char *have = event_ids->c.items[k]->str_val ? event_ids->c.items[k]->str_val : "";
            if (strcmp(have, eid) == 0) {
                json_free(event);
                json_free(validated);
                json_free(event_ids);
                spgw_fail(errbuf, errsz, "DiscussionValidationError:room event ids must be unique");
                return NULL;
            }
        }
        json_append(event_ids, json_string(eid));
        json_append(validated, event);
        previous_seq = (long long)json_get_num(event, "seq", 0);
    }
    json_free(event_ids);
    char *s = spgw_dump(validated);
    json_free(validated);
    return s;
}

/* ================================================================
 *  Failure-reason vocabulary seam
 *  (bots/failure_reasons.py ALL_REASONS; the C tree keeps the list in
 *  tools/... — bind it here so turn.failed validation stays honest.)
 * ================================================================ */

typedef bool (*spgw_failure_reason_fn)(const char *reason);
static spgw_failure_reason_fn g_spgw_failure_reason;

void slermes_hosted_room_discussion_bind_failure_reasons(spgw_failure_reason_fn fn) {
    g_spgw_failure_reason = fn;
}

bool slermes_failure_reason_known(const char *reason) {
    if (!g_spgw_failure_reason) return false;
    return g_spgw_failure_reason(reason ? reason : "");
}
