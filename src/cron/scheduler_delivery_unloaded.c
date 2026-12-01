/* scheduler_delivery_unloaded.c — C11 port of cron/scheduler_delivery_unloaded.py (7 defs).
 *
 *   _saved_home_channel, _unloaded_home_platforms, _unloaded_home_error, _note_unloaded_homes,
 *   moved_platform_hint, _primary_registration, _moved_platform_ref
 *
 * Seam model: every lazy import of the reference is one sdu_seam(io, name, args) call, traced by NAME on
 * io->trace (see include/hermes_scheduler_delivery_unloaded.h for the name -> import table). Results are
 * caller-owned; args are freed by the seam. A raise arrives as {"__raise__","message"}; these defs have no
 * exception channel in C, so a raise reads as the seam's absent value (documented per function).
 *
 * The reference's non-call module constants (_CORE_HOME_PLATFORMS, and _KNOWN_DELIVERY_PLATFORMS /
 * _NON_PUSH_ORIGIN_PLATFORMS of cron.scheduler_delivery) are baked below with their live values and are
 * overridable — a constant is not a call, so seaming one would trace a token the reference never records.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>
#include <ctype.h>

#include "hermes_json.h"
#include "hermes_scheduler_delivery_unloaded.h"

/* ── reference constants (cron/scheduler_delivery.py:33,38 and scheduler_delivery_unloaded.py:19) ──── */
static const char *const SDU_KNOWN_DEFAULT[]    = {"webhook"};
static const char *const SDU_NON_PUSH_DEFAULT[] = {"api_server"};
static const char *const SDU_CORE_HOME[]        = {"local", "relay", "msgraph_webhook"};

static const char *const *g_known    = SDU_KNOWN_DEFAULT;
static size_t             g_n_known   = sizeof SDU_KNOWN_DEFAULT / sizeof SDU_KNOWN_DEFAULT[0];
static const char *const *g_non_push  = SDU_NON_PUSH_DEFAULT;
static size_t             g_n_non_push = sizeof SDU_NON_PUSH_DEFAULT / sizeof SDU_NON_PUSH_DEFAULT[0];

void sdu_set_delivery_platform_sets(const char *const *known, size_t n_known,
                                    const char *const *non_push, size_t n_non_push) {
    g_known     = known ? known : SDU_KNOWN_DEFAULT;
    g_n_known   = known ? n_known : sizeof SDU_KNOWN_DEFAULT / sizeof SDU_KNOWN_DEFAULT[0];
    g_non_push  = non_push ? non_push : SDU_NON_PUSH_DEFAULT;
    g_n_non_push = non_push ? n_non_push : sizeof SDU_NON_PUSH_DEFAULT / sizeof SDU_NON_PUSH_DEFAULT[0];
}

/* ── plumbing ─────────────────────────────────────────────────────────────── */
static char *sdu_strdup(const char *s) {
    const char *p = s ? s : "";
    size_t n = strlen(p);
    char *o = (char *)malloc(n + 1);
    if (o) memcpy(o, p, n + 1);
    return o;
}
static const char *sdu_sval(const json_t *v) {
    return (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
}
static bool sdu_truthy(const json_t *v) {
    if (!v) return false;
    switch (v->type) {
        case JSON_NULL: return false;
        case JSON_BOOL: return v->bool_val;
        case JSON_NUMBER: return v->num_val != 0.0;
        case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
        case JSON_ARRAY: case JSON_OBJECT: return v->c.count > 0;
    }
    return false;
}
static bool sdu_is_raise(const json_t *r) {
    return r && r->type == JSON_OBJECT && json_obj_get(r, "__raise__") != NULL;
}
/* Python str.strip().lower() into a fresh malloc'd string. */
static char *sdu_strip_lower(const char *s) {
    const char *p = s ? s : "";
    while (*p && isspace((unsigned char)*p)) p++;
    size_t n = strlen(p);
    while (n && isspace((unsigned char)p[n - 1])) n--;
    char *o = (char *)malloc(n + 1);
    if (!o) return NULL;
    for (size_t i = 0; i < n; i++) o[i] = (char)tolower((unsigned char)p[i]);
    o[n] = '\0';
    return o;
}
/* One seam fire: trace the NAME, call the recorder, free the args. Result is caller-owned. */
static json_t *sdu_seam(sdu_io_t *io, const char *name, json_t *args) {
    if (io && io->trace && io->trace->type == JSON_ARRAY) json_append(io->trace, json_string(name));
    json_t *r = (io && io->call) ? io->call(io, name, args) : NULL;
    if (args) json_free(args);
    return r ? r : json_null();
}
static json_t *sdu_obj(void) { return json_object(); }

/* growable string (no fixed caps: platform names and remedies are caller data) */
typedef struct { char *p; size_t n, cap; } sdu_buf_t;
static bool sdu_buf_reserve(sdu_buf_t *b, size_t extra) {
    if (b->n + extra + 1 <= b->cap) return true;
    size_t cap = b->cap ? b->cap * 2 : 128;
    while (cap < b->n + extra + 1) cap *= 2;
    char *q = (char *)realloc(b->p, cap);
    if (!q) return false;
    b->p = q; b->cap = cap;
    return true;
}
static void sdu_buf_add(sdu_buf_t *b, const char *s) {
    size_t m = strlen(s ? s : "");
    if (!sdu_buf_reserve(b, m)) return;
    memcpy(b->p + b->n, s ? s : "", m);
    b->n += m; b->p[b->n] = '\0';
}
static void sdu_buf_addf(sdu_buf_t *b, const char *fmt, ...) {
    char tmp[1024];
    va_list ap; va_start(ap, fmt);
    vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    sdu_buf_add(b, tmp);
}
static char *sdu_buf_take(sdu_buf_t *b) {
    if (!b->p) return sdu_strdup("");
    return b->p;
}

static bool sdu_in_set(const char *name, const char *const *set, size_t n) {
    if (!name) return false;
    for (size_t i = 0; i < n; i++)
        if (set[i] && strcmp(set[i], name) == 0) return true;
    return false;
}
static bool sdu_is_core_home(const char *name) {
    return sdu_in_set(name, g_known, g_n_known)
        || sdu_in_set(name, g_non_push, g_n_non_push)
        || sdu_in_set(name, SDU_CORE_HOME, sizeof SDU_CORE_HOME / sizeof SDU_CORE_HOME[0]);
}
static bool sdu_array_has_str(const json_t *arr, const char *s) {
    if (!arr || arr->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < arr->c.count; i++) {
        json_t *e = json_get(arr, i);
        if (e && e->type == JSON_STRING && strcmp(sdu_sval(e), s ? s : "") == 0) return true;
    }
    return false;
}
static int sdu_cmp_str(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

/* 1. _saved_home_channel(platform_name) -> dict
 *    block = _merged_platform_block(get_hermes_home(), platform_name)
 *    return home if isinstance(home, dict) and home.get("chat_id") else {}      */
json_t *sdu_saved_home_channel(sdu_io_t *io, const char *platform_name) {
    json_t *home = sdu_seam(io, "get_hermes_home", sdu_obj());
    json_t *a = sdu_obj();
    json_set(a, "home", json_copy(home));
    json_set(a, "platform", json_string(platform_name ? platform_name : ""));
    json_free(home);
    json_t *block = sdu_seam(io, "merged_platform_block", a);
    json_t *hc = (block && block->type == JSON_OBJECT) ? json_obj_get(block, "home_channel") : NULL;
    json_t *out = json_object();
    if (hc && hc->type == JSON_OBJECT && sdu_truthy(json_obj_get(hc, "chat_id"))) {
        json_free(out);
        out = json_copy(hc);
    }
    json_free(block);
    return out;
}

/* 2. _unloaded_home_platforms() -> list[str] */
json_t *sdu_unloaded_home_platforms(sdu_io_t *io) {
    /* moved = frozenset(f.platform for f in LEFT_CORE if f.platform) */
    json_t *lc = sdu_seam(io, "LEFT_CORE", sdu_obj());
    json_t *moved = json_array();
    if (lc && lc->type == JSON_ARRAY) {
        for (size_t i = 0; i < lc->c.count; i++) {
            json_t *e = json_get(lc, i);
            const char *p = NULL;
            if (e && e->type == JSON_STRING) p = e->str_val;
            else if (e && e->type == JSON_OBJECT) p = json_get_str(e, "platform", NULL);
            if (p && *p) json_append(moved, json_string(p));
        }
    }
    json_free(lc);

    /* saved = sorted(n for n, block in platform_blocks(get_hermes_home(), also=moved).items()
     *                if isinstance(block.get("home_channel"), dict) and block["home_channel"].get("chat_id")) */
    json_t *home = sdu_seam(io, "get_hermes_home", sdu_obj());
    json_t *a = sdu_obj();
    json_set(a, "home", json_copy(home));
    json_set(a, "also", json_copy(moved));
    json_free(home);
    json_free(moved);
    json_t *blocks = sdu_seam(io, "platform_blocks", a);

    char **saved = NULL;
    size_t nsaved = 0, capsaved = 0;
    if (blocks && blocks->type == JSON_OBJECT) {
        for (size_t i = 0; i < blocks->c.count; i++) {
            const char *name = blocks->c.keys ? blocks->c.keys[i] : NULL;
            json_t *block = blocks->c.items[i];
            if (!name || !block || block->type != JSON_OBJECT) continue;
            json_t *hc = json_obj_get(block, "home_channel");
            if (!hc || hc->type != JSON_OBJECT) continue;
            if (!sdu_truthy(json_obj_get(hc, "chat_id"))) continue;
            if (nsaved == capsaved) {
                size_t cap = capsaved ? capsaved * 2 : 8;
                char **q = (char **)realloc(saved, cap * sizeof *q);
                if (!q) continue;
                saved = q; capsaved = cap;
            }
            saved[nsaved++] = sdu_strdup(name);
        }
    }
    json_free(blocks);
    if (nsaved > 1) qsort(saved, nsaved, sizeof *saved, sdu_cmp_str);

    /* list(_delivery._iter_home_target_platforms()) -- discovers plugins so registry lookups are final */
    json_free(sdu_seam(io, "iter_home_target_platforms", sdu_obj()));

    json_t *out = json_array();
    for (size_t i = 0; i < nsaved; i++) {
        const char *name = saved[i];
        if (!sdu_is_core_home(name)) {
            json_t *ra = sdu_obj();
            json_set(ra, "name", json_string(name));
            json_t *reg = sdu_seam(io, "platform_registry_get", ra);
            /* platform_registry.get(name) is None -> unregistered. A raise is not None: treated as loaded. */
            bool unregistered = reg && reg->type == JSON_NULL && !sdu_is_raise(reg);
            json_free(reg);
            if (unregistered) json_append(out, json_string(name));
        }
        free(saved[i]);
    }
    free(saved);
    return out;
}

/* 3. _unloaded_home_error(platform_name) -> str */
char *sdu_unloaded_home_error(sdu_io_t *io, const char *platform_name) {
    const char *name = platform_name ? platform_name : "";
    json_t *a = sdu_obj();
    json_set(a, "name", json_string(name));
    json_t *hint = sdu_seam(io, "platform_install_hint", a);
    const char *remedy = (hint && hint->type == JSON_STRING && hint->str_val && hint->str_val[0])
                         ? hint->str_val : NULL;
    sdu_buf_t b = {0};
    sdu_buf_addf(&b, "%s home channel skipped: no loaded plugin provides the platform", name);
    if (remedy) sdu_buf_add(&b, remedy);
    else sdu_buf_addf(&b, ". Install or enable the plugin that provides '%s' (`hermes plugins list`)", name);
    sdu_buf_addf(&b, ", or remove platforms.%s.home_channel from config.yaml", name);
    json_free(hint);
    return sdu_buf_take(&b);
}

/* 4. _note_unloaded_homes(names, skipped) */
void sdu_note_unloaded_homes(sdu_io_t *io, json_t *names, json_t *skipped) {
    if (!skipped || skipped->type != JSON_ARRAY) return;   /* `if skipped is not None and ...` */
    if (!names || names->type != JSON_ARRAY) return;
    for (size_t i = 0; i < names->c.count; i++) {
        json_t *e = json_get(names, i);
        const char *name = sdu_sval(e);
        char *err = sdu_unloaded_home_error(io, name);
        if (err && !sdu_array_has_str(skipped, err)) json_append(skipped, json_string(err));
        free(err);
    }
}

/* 5. moved_platform_hint(platform_name) -> str | None ("" when loaded) */
json_t *sdu_moved_platform_hint(sdu_io_t *io, const char *platform_name) {
    char *name = sdu_strip_lower(platform_name);
    if (!name) return json_string("");
    json_t *a = sdu_obj();
    json_set(a, "name", json_string(name));
    json_t *reg = sdu_seam(io, "platform_registry_get", a);
    bool loaded = reg && reg->type != JSON_NULL;
    json_free(reg);
    if (loaded) { free(name); return json_string(""); }
    json_t *a2 = sdu_obj();
    json_set(a2, "name", json_string(name));
    free(name);
    json_t *hint = sdu_seam(io, "platform_install_hint", a2);
    /* returned VERBATIM (python `return "" if platform_registry.get(name) else
     * platform_install_hint(name)`): a str, or None which the callers' f-string renders "None". */
    json_t *out = json_copy(hint);
    json_free(hint);
    return out;
}

/* 6. _primary_registration(platform_key) -> PlatformEntry | None */
json_t *sdu_primary_registration(sdu_io_t *io, const char *platform_key) {
    json_t *root = sdu_seam(io, "get_default_hermes_root", sdu_obj());
    json_t *a = sdu_obj();
    json_set(a, "root", json_copy(root));
    json_free(root);
    json_t *scope = sdu_seam(io, "hermes_home_key", a);
    json_t *a2 = sdu_obj();
    json_set(a2, "platform", json_string(platform_key ? platform_key : ""));
    json_set(a2, "scope", json_copy(scope));
    json_free(scope);
    json_t *snap = sdu_seam(io, "snapshot_registration", a2);
    json_t *entry = json_null();
    if (snap && snap->type == JSON_ARRAY && snap->c.count > 0) {
        json_t *first = json_get(snap, 0);
        json_free(entry);
        entry = first ? json_copy(first) : json_null();
    }
    json_free(snap);
    return entry;
}

/* 7. _moved_platform_ref(platform_key, ref) -> (chat_id, thread_id, error) */
json_t *sdu_moved_platform_ref(sdu_io_t *io, const char *platform_key, const char *ref) {
    const char *key = platform_key ? platform_key : "";
    const char *r = ref ? ref : "";
    json_t *entry = sdu_primary_registration(io, key);
    json_t *a = sdu_obj();
    json_set(a, "entry", json_copy(entry));
    json_set(a, "platform", json_string(key));
    json_set(a, "ref", json_string(r));
    json_t *claimed = sdu_seam(io, "entry_parsed_target", a);
    if (claimed && claimed->type != JSON_NULL) {   /* `if (claimed := ...) is not None: return claimed` */
        json_free(entry);
        return claimed;
    }
    json_free(claimed);
    /* chat_id, _, thread_id = ref.partition(":") */
    const char *colon = strchr(r, ':');
    char *chat = colon ? (char *)malloc((size_t)(colon - r) + 1) : sdu_strdup(r);
    if (colon) { memcpy(chat, r, (size_t)(colon - r)); chat[colon - r] = '\0'; }
    const char *thread = (colon && colon[1]) ? colon + 1 : NULL;   /* thread_id or None */
    json_t *a2 = sdu_obj();
    json_set(a2, "entry", json_copy(entry));
    json_set(a2, "platform", json_string(key));
    json_set(a2, "ref", json_string(r));
    json_set(a2, "chat_id", json_string(chat ? chat : ""));
    json_set(a2, "thread_id", thread ? json_string(thread) : json_null());
    free(chat);
    json_free(entry);
    return sdu_seam(io, "validated_target", a2);
}
