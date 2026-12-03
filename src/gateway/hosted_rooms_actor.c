/* hosted_rooms_actor.c -- _validate_actor from gateway/hosted_rooms.py.
 *
 * The C stub it replaces was:
 *     char *validate_actor(const char *value, const char *kind) { (void)kind; return _canonical_json(value); }
 * -- it ignored `kind` entirely, so an actor of kind "user" was accepted for an event only gateways
 * may append ("turn.started"), and it never checked the field set.
 *
 * Python:
 *   value must be a dict; unknown keys rejected; value["kind"] must be one of user/member/gateway/
 *   system and must be allowed to append this event kind; value["id"] goes through identifier()
 *   (strip, 1..128, ^[A-Za-z0-9][A-Za-z0-9._:-]*$); display_name/profile/connection_id are optional,
 *   stripped, length-bounded, dropped when empty; the result is emitted as canonical JSON
 *   (sort_keys, separators (",", ":"), ensure_ascii=False) and must fit 4 KiB.
 *
 * Refusals answer ERROR:HostedRoomError -- the marker the twin's on_error hook writes -- because the
 * port returns text, not an exception.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "hosted_rooms_rows.h"

typedef struct { char *p; size_t n, cap; } ar_sbuf;

static void ar_add(ar_sbuf *b, const char *s) {
    size_t add = strlen(s);
    if (b->n + add + 1 > b->cap) {
        size_t want = (b->n + add + 1) * 2;
        char *np = (char *)realloc(b->p, want);
        if (!np) return;
        b->p = np;
        b->cap = want;
    }
    memcpy(b->p + b->n, s, add);
    b->n += add;
    b->p[b->n] = 0;
}

static void ar_dump(ar_sbuf *b, const json_t *node) {
    char *s = json_dumps_default(node);
    if (s) { ar_add(b, s); free(s); }
}

/* json.dumps(..., sort_keys=True, separators=(",", ":"), ensure_ascii=False) */
static const char **g_keys;

static int cmp_index(const void *a, const void *b) {
    return strcmp(g_keys[*(const int *)a], g_keys[*(const int *)b]);
}

static void compact_node(const json_t *n, ar_sbuf *b) {
    if (!n) { ar_add(b, "null"); return; }
    if (n->type == JSON_OBJECT) {
        int cnt = (int)n->c.count;
        int *order = (int *)malloc(sizeof(int) * (size_t)(cnt ? cnt : 1));
        if (!order) { ar_add(b, "{}"); return; }
        for (int i = 0; i < cnt; i++) order[i] = i;
        g_keys = (const char **)n->c.keys;
        qsort(order, (size_t)cnt, sizeof(int), cmp_index);
        ar_add(b, "{");
        for (int i = 0; i < cnt; i++) {
            int k = order[i];
            if (i) ar_add(b, ",");
            json_t *kt = json_string(n->c.keys[k]);
            ar_dump(b, kt);
            json_free(kt);
            ar_add(b, ":");
            compact_node(n->c.items[k], b);
        }
        ar_add(b, "}");
        free(order);
        return;
    }
    if (n->type == JSON_ARRAY) {
        ar_add(b, "[");
        for (size_t i = 0; i < n->c.count; i++) {
            if (i) ar_add(b, ",");
            compact_node(n->c.items[i], b);
        }
        ar_add(b, "]");
        return;
    }
    ar_dump(b, n);
}

#define AR_MAX_ID 128
#define AR_MAX_LABEL 200

static int is_space(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

/* strip + bound + fullmatch ^[A-Za-z0-9][A-Za-z0-9._:-]*$ */
static int identifier_ok(const char *raw, size_t max_chars, const char **out_start, size_t *out_len) {
    if (!raw) return 0;
    const char *s = raw;
    while (is_space((unsigned char)*s)) s++;
    const char *e = s + strlen(s);
    while (e > s && is_space((unsigned char)e[-1])) e--;
    size_t len = (size_t)(e - s);
    if (!len || len > max_chars) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        int alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        if (i == 0) { if (!alnum) return 0; continue; }
        if (!alnum && c != '.' && c != '_' && c != ':' && c != '-') return 0;
    }
    *out_start = s;
    *out_len = len;
    return 1;
}

static int actor_field_allowed(const char *k) {
    return !strcmp(k, "kind") || !strcmp(k, "id") || !strcmp(k, "display_name") ||
           !strcmp(k, "profile") || !strcmp(k, "connection_id");
}

static int kind_allowed_for_actor(const char *actor_kind, const char *kind) {
    static const char *user_kinds[] = { "message.user", 0 };
    static const char *member_kinds[] = { "message.member", 0 };
    static const char *gateway_kinds[] = {
        "member.unavailable", "room.activity", "room.assignment", "room.continued", "room.routed",
        "room.stop_requested", "turn.deferred", "turn.reassigned", "turn.cancelled", "turn.failed",
        "turn.settled", "turn.started", 0 };
    static const char *system_kinds[] = {
        "authority.claimed", "authority.lost", "room.context_set", "room.created", "room.disbanded",
        "room.members_changed", "room.renamed", 0 };
    const char **list = NULL;
    if (!strcmp(actor_kind, "user")) list = user_kinds;
    else if (!strcmp(actor_kind, "member")) list = member_kinds;
    else if (!strcmp(actor_kind, "gateway")) list = gateway_kinds;
    else if (!strcmp(actor_kind, "system")) list = system_kinds;
    else return 0;
    for (int i = 0; list[i]; i++) if (!strcmp(list[i], kind)) return 1;
    return 0;
}

char *validate_actor(const char *value, const char *kind) {
    const char *err = "ERROR:HostedRoomError";
    if (!value || !kind) return strdup(err);
    char *perr = NULL;
    json_t *v = json_parse(value, &perr);
    free(perr);
    if (!v) return strdup(err);
    if (v->type != JSON_OBJECT) { json_free(v); return strdup(err); }

    for (size_t i = 0; i < v->c.count; i++) {
        if (!actor_field_allowed(v->c.keys[i])) { json_free(v); return strdup(err); }
    }

    json_t *knode = json_obj_get(v, "kind");
    if (!knode || knode->type != JSON_STRING) { json_free(v); return strdup(err); }
    const char *actor_kind = knode->str_val;
    if (!kind_allowed_for_actor(actor_kind, kind)) { json_free(v); return strdup(err); }

    json_t *idnode = json_obj_get(v, "id");
    const char *id_start = NULL;
    size_t id_len = 0;
    if (!idnode || idnode->type != JSON_STRING ||
        !identifier_ok(idnode->str_val, AR_MAX_ID, &id_start, &id_len)) {
        json_free(v);
        return strdup(err);
    }

    json_t *out = json_object();
    json_set(out, "kind", json_string(actor_kind));
    char *idcopy = (char *)malloc(id_len + 1);
    if (!idcopy) { json_free(out); json_free(v); return strdup(err); }
    memcpy(idcopy, id_start, id_len);
    idcopy[id_len] = 0;
    json_set(out, "id", json_string(idcopy));
    free(idcopy);

    struct { const char *name; size_t max_chars; } opt[] = {
        { "display_name", AR_MAX_LABEL }, { "profile", AR_MAX_ID }, { "connection_id", AR_MAX_ID },
    };
    for (size_t i = 0; i < sizeof opt / sizeof opt[0]; i++) {
        json_t *f = json_obj_get(v, opt[i].name);
        if (!f || f->type == JSON_NULL) continue;
        if (f->type != JSON_STRING) { json_free(out); json_free(v); return strdup(err); }
        const char *s = f->str_val;
        while (is_space((unsigned char)*s)) s++;
        const char *e = s + strlen(s);
        while (e > s && is_space((unsigned char)e[-1])) e--;
        size_t len = (size_t)(e - s);
        if (len > opt[i].max_chars) { json_free(out); json_free(v); return strdup(err); }
        if (!len) continue;
        char *tmp = (char *)malloc(len + 1);
        if (!tmp) continue;
        memcpy(tmp, s, len);
        tmp[len] = 0;
        json_set(out, opt[i].name, json_string(tmp));
        free(tmp);
    }

    ar_sbuf b;
    memset(&b, 0, sizeof b);
    compact_node(out, &b);
    json_free(out);
    json_free(v);
    if (b.n > 4096) { free(b.p); return strdup(err); }   /* _actor_json max_bytes = 4 KiB */
    return b.p ? b.p : strdup("{}");
}
