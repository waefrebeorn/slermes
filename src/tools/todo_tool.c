/*
 * port_tools_todo_tool.c — C port of tools/todo_tool.py
 *
 * Todo Tool Module - Planning & Task Management
 */

#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "slermes_json.h"
#include <stdbool.h>

#define MAX_TODO_CONTENT_CHARS 4000
#define MAX_TODO_ITEMS 256
#define MAX_ITEMS 256
#define MAX_ID_LEN 64
#define MAX_CONTENT_LEN 4096

typedef struct {
    char id[MAX_ID_LEN];
    char content[MAX_CONTENT_LEN];
    char status[16];
    /* Python's items carry an optional "parent"; _normalize_order returns the list UNTOUCHED when any
     * item has one, because lifting a step would tear a subtask away from its siblings. Without this
     * field the port could not express that rule at all. */
    int has_parent;
    char parent_id[MAX_ID_LEN];
} TodoItem;

static TodoItem *_items = NULL;   /* heap-backed: no 1MB landlocked static */
static int _item_count = 0;

/* PoP: todo_tool_check_requirements @ tools/todo_tool.py:check_todo_requirements */
/* Todo tool has no external requirements — always available. */
bool todo_tool_check_requirements(void) { /* Python default is also a no-op */ 
    return true;
}

/* ── store population ────────────────────────────────────────────────────
 * The store existed but NOTHING EVER FILLED IT: _items stayed NULL and _item_count stayed 0, so
 * has_items() always answered false, format_for_injection() always returned NULL and
 * _normalize_order() always fell out of its empty guard. A port whose only observable is "empty" is not
 * a port. These two functions are the missing data path: JSON in (the shape the Python tool accepts),
 * JSON out (so a test can compare the resulting ORDER, which is the only thing _normalize_order
 * changes).
 */

/* PoP: todo_tool_set_items @ tools/todo_tool.py:_normalize_order (store side)
 * Accepts a JSON array of {id, content, status, parent?}. Returns the number of items stored, or -1 on
 * malformed input. Later items past MAX_TODO_ITEMS are ignored rather than truncated mid-list. */
int todo_tool_set_items(const char *json) {
    if (!json) return -1;
    json_t *arr = json_parse(json, NULL);
    if (!arr || arr->type != JSON_ARRAY) { if (arr) json_free(arr); return -1; }
    size_t n = json_len(arr);
    if (n > MAX_TODO_ITEMS) n = MAX_TODO_ITEMS;
    TodoItem *fresh = n ? (TodoItem *)calloc(n, sizeof(TodoItem)) : NULL;
    if (n && !fresh) { json_free(arr); return -1; }
    for (size_t i = 0; i < n; i++) {
        json_t *it = json_array_get(arr, (int)i);
        if (!it || it->type != JSON_OBJECT) { free(fresh); json_free(arr); return -1; }
        const char *id = json_string_value_safe(json_object_get(it, "id"));
        const char *content = json_string_value_safe(json_object_get(it, "content"));
        const char *status = json_string_value_safe(json_object_get(it, "status"));
        json_t *parent = json_object_get(it, "parent");
        snprintf(fresh[i].id, sizeof(fresh[i].id), "%s", id ? id : "");
        snprintf(fresh[i].content, sizeof(fresh[i].content), "%s", content ? content : "");
        snprintf(fresh[i].status, sizeof(fresh[i].status), "%s", status ? status : "");
        fresh[i].has_parent = (parent && parent->type != JSON_NULL) ? 1 : 0;
        if (fresh[i].has_parent) {
            const char *pv = json_string_value_safe(parent);
            snprintf(fresh[i].parent_id, sizeof(fresh[i].parent_id), "%s", pv ? pv : "");
            if (fresh[i].parent_id[0] == '\0') fresh[i].has_parent = 0;
        }
    }
    json_free(arr);
    free(_items);
    _items = fresh;
    _item_count = (int)n;
    return _item_count;
}

/* PoP: todo_tool_items_json @ tools/todo_tool.py:_normalize_order (store side)
 * Current store as a JSON array of ids, in ORDER. This is what a parity test compares: _normalize_order
 * changes order and nothing else. */
char *todo_tool_items_json(void) {
    json_t *arr = json_array();
    if (!arr) return NULL;
    for (int i = 0; i < _item_count; i++)
        json_array_append(arr, json_string(_items[i].id));
    char *out = json_serialize(arr);
    json_free(arr);
    return out;
}

/* PoP: todo_tool_has_items @ tools/todo_tool.py:has_items */

/* Port of Python tools/todo_tool.py:has_items */
/* Check if there are any items in the list. */
int todo_tool_has_items(void)
{
    return _item_count > 0;
}

/* PoP: todo_tool_format_for_injection @ tools/todo_tool.py:format_for_injection */

/* Port of Python tools/todo_tool.py:format_for_injection */
/* Render the todo list for post-compression injection. Returns NULL if empty. */
/* growable line sink -- the flat malloc(active * MAX_CONTENT_LEN) sizing under-allocates once
 * nested lines are indented and parents are kept for active descendants. */
typedef struct { char *buf; size_t len, cap; } tdt_sink;

static int tdt_sink_add(tdt_sink *sk, const char *text) {
    size_t n = strlen(text);
    if (sk->len + n + 1 > sk->cap) {
        size_t ncap = sk->cap ? sk->cap : 512;
        while (sk->len + n + 1 > ncap) ncap *= 2;
        char *nb = (char *)realloc(sk->buf, ncap);
        if (!nb) return 0;
        sk->buf = nb; sk->cap = ncap;
    }
    memcpy(sk->buf + sk->len, text, n);
    sk->len += n;
    sk->buf[sk->len] = '\0';
    return 1;
}

static int tdt_is_active_status(const char *st) {
    return strcmp(st, "pending") == 0 || strcmp(st, "in_progress") == 0;
}

static const char *tdt_marker_for(const char *st) {
    if (strcmp(st, "completed") == 0) return "[x]";
    if (strcmp(st, "in_progress") == 0) return "[>]";
    if (strcmp(st, "pending") == 0) return "[ ]";
    if (strcmp(st, "cancelled") == 0) return "[~]";
    return "[?]";
}

/* Mirror of Python's nested render(item, depth, out) -> bool.
 * Children are rendered FIRST into their own sink, because `keep` depends on has_active_kid; the item's
 * own line is then emitted before the child lines. A cycle in parent refs cannot hang this: depth is
 * capped. */
static int tdt_render_item(int idx, int depth, tdt_sink *out) {
    if (depth > 32) return 0;
    tdt_sink kids = {0};
    int has_active_kid = 0;
    for (int i = 0; i < _item_count; i++) {
        if (!_items[i].has_parent) continue;
        if (strcmp(_items[i].parent_id, _items[idx].id) != 0) continue;
        has_active_kid |= tdt_render_item(i, depth + 1, &kids);
    }
    int keep = tdt_is_active_status(_items[idx].status) || has_active_kid;
    if (keep) {
        char line[MAX_CONTENT_LEN + 256];
        char indent[68];
        int d = depth * 2; if (d > 64) d = 64;
        memset(indent, ' ', (size_t)d); indent[d] = '\0';
        snprintf(line, sizeof(line), "%s- %s %s. %s (%s)", indent,
                 tdt_marker_for(_items[idx].status), _items[idx].id,
                 _items[idx].content, _items[idx].status);
        tdt_sink_add(out, line);
        if (kids.len) { tdt_sink_add(out, "\n"); tdt_sink_add(out, kids.buf); }
    }
    free(kids.buf);
    return keep;
}

/* PoP: todo_tool_format_for_injection @ tools/todo_tool.py:format_for_injection
 *
 * Python renders a TREE: a children map keyed by parent, roots only at the top level, each item
 * recursed before it is emitted, depth indented by two spaces per level, and a parent KEPT (with its
 * real status marker) whenever any descendant is active so subtasks keep their context. The previous
 * body was a flat loop over active items: it ignored parent entirely, emitted no indentation, dropped
 * parents whose children were active, and sized its buffer as active*MAX_CONTENT_LEN.
 * Returns NULL when nothing is active, as Python returns None. */
char *todo_tool_format_for_injection(void)
{
    if (_item_count == 0 || !_items) return NULL;

    tdt_sink out = {0};
    if (!tdt_sink_add(&out, "[Your active task list was preserved across context compression]")) return NULL;
    size_t before = out.len;
    int emitted = 0;
    for (int i = 0; i < _item_count; i++) {
        if (_items[i].has_parent) continue;          /* roots only; children come through recursion */
        size_t mark = out.len;
        if (!tdt_sink_add(&out, "\n")) { free(out.buf); return NULL; }
        if (!tdt_render_item(i, 0, &out)) out.len = mark, out.buf[out.len] = '\0';
        else emitted++;
    }
    if (!emitted) { free(out.buf); return NULL; }    /* Python: len(lines) > 1 else None */
    (void)before;
    slermes_log(LOG_DEBUG, "todo_tool", "Formatted %d root item(s) for injection", emitted);
    return out.buf;
}

/* PoP: todo_tool_sanitize_parents @ tools/todo_tool.py:_sanitize_parents
 *
 * LIVE Python, in place:
 *   for item in items:                       # drop refs to ids that do not exist
 *       if item.get("parent") and item["parent"] not in by_id: item.pop("parent")
 *   for item in items:                       # break cycles
 *       walked, node = {item["id"]: item}, item
 *       while node.get("parent"):
 *           if node["parent"] in walked:
 *               walked[node["parent"]].pop("parent")   # cut AT the node the loop returns to
 *               break
 *           node = by_id[node["parent"]]
 *           walked[node["id"]] = node
 *
 * This function did not exist in the C at all: a todo list with a dangling parent or a parent cycle
 * would have been rendered as-is, and the recursive render added for format_for_injection would walk
 * that cycle until the depth cap. Cutting at the node the walk RETURNS TO (not at the starting item)
 * is the part worth keeping: an item may hang below a cycle and legitimately keep its link.
 */
int todo_tool_sanitize_parents(void)
{
    if (!_items || _item_count <= 0) return 0;
    int changed = 0;
    for (int i = 0; i < _item_count; i++) {
        if (!_items[i].has_parent) continue;
        int exists = 0;
        for (int j = 0; j < _item_count; j++)
            if (strcmp(_items[j].id, _items[i].parent_id) == 0) { exists = 1; break; }
        if (!exists) { _items[i].has_parent = 0; _items[i].parent_id[0] = '\0'; changed++; }
    }
    for (int i = 0; i < _item_count; i++) {
        int walked[MAX_ITEMS];
        int nwalked = 0;
        int node = i;
        walked[nwalked++] = node;
        while (_items[node].has_parent) {
            int pid = -1;
            for (int j = 0; j < _item_count; j++)
                if (strcmp(_items[j].id, _items[node].parent_id) == 0) { pid = j; break; }
            if (pid < 0) { _items[node].has_parent = 0; _items[node].parent_id[0] = '\0'; changed++; break; }
            int in_walk = -1;
            for (int k = 0; k < nwalked; k++)
                if (strcmp(_items[walked[k]].id, _items[pid].id) == 0) { in_walk = walked[k]; break; }
            if (in_walk >= 0) { _items[in_walk].has_parent = 0; _items[in_walk].parent_id[0] = '\0'; changed++; break; }
            node = pid;
            if (nwalked < MAX_ITEMS) walked[nwalked++] = node;
        }
    }
    return changed;
}

int todo_tool__dedupe_by_id(TodoItem *items, int count);   /* defined below */

/* store-level wrapper: Python's _dedupe_by_id is a static method over a list; the store owns the list,
 * so this is the callable form. Takes no locks -- the store is single-threaded by contract, like the rest. */
int todo_tool_dedupe_store(void)
{
    if (!_items || _item_count <= 0) return 0;
    int n = todo_tool__dedupe_by_id(_items, _item_count);
    _item_count = n;
    return n;
}

/* parents as JSON, for parity tests: [{"id":..,"parent":..|null}] */
char *todo_tool_items_parents_json(void) {
    json_t *arr = json_array();
    if (!arr) return NULL;
    for (int i = 0; i < _item_count; i++) {
        json_t *o = json_object();
        json_object_set(o, "id", json_string(_items[i].id));
        json_object_set(o, "parent", _items[i].has_parent ? json_string(_items[i].parent_id) : json_null());
        json_array_append(arr, o);
    }
    char *out = json_serialize(arr);
    json_free(arr);
    return out;
}

/* PoP: todo_tool__cap_content @ tools/todo_tool.py:_cap_content */

/* Port of Python tools/todo_tool.py:_cap_content */
/* Truncate oversized todo content to MAX_TODO_CONTENT_CHARS. */
/* byte length of the UTF-8 sequence starting at p (1 for ASCII, up to 4) */
static size_t tdt_utf8_len(unsigned char c) {
    if (c < 0x80) return 1;
    if ((c & 0xE0) == 0xC0) return 2;
    if ((c & 0xF0) == 0xE0) return 3;
    if ((c & 0xF8) == 0xF0) return 4;
    return 1;
}

char *todo_tool__cap_content(const char *content)
{
    /* LIVE Python: len() counts CODE POINTS, and _TRUNCATION_MARKER is 13 characters
     * ("\u2026 [truncated]"). The old body compared strlen() -- BYTES -- against 4000 and kept
     * 4000 - strlen(marker) = 3985 BYTES, because the ellipsis is 3 bytes in UTF-8. Two consequences:
     *   * for plain ASCII it cut 2 characters early (3985 kept where Python keeps 3987), so the
     *     truncation point itself disagreed;
     *   * for non-ASCII it cut at a byte boundary, which can split a multi-byte sequence and emit
     *     invalid UTF-8 into a model prompt.
     * Now: walk code points, keep up to (4000 - 13) of them, never mid-character. */
    if (!content) return strdup("");

    const char *marker = "\xE2\x80\xA6 [truncated]";   /* U+2026 + " [truncated]" = 13 chars, 15 bytes */
    const size_t marker_chars = 13;
    const size_t limit = (size_t)MAX_TODO_CONTENT_CHARS;

    size_t chars = 0, bytes = 0;
    const char *p = content;
    while (*p) {
        size_t w = tdt_utf8_len((unsigned char)*p);
        for (size_t k = 1; k < w && p[k]; k++) if (((unsigned char)p[k] & 0xC0) != 0x80) { w = k; break; }
        chars++; bytes += w; p += w;
    }
    if (chars <= limit) return strdup(content);

    size_t keep_chars = limit - marker_chars;
    size_t keep_bytes = 0, seen = 0;
    for (const char *q = content; *q && seen < keep_chars; seen++) {
        size_t w = tdt_utf8_len((unsigned char)*q);
        for (size_t k = 1; k < w && q[k]; k++) if (((unsigned char)q[k] & 0xC0) != 0x80) { w = k; break; }
        keep_bytes += w; q += w;
    }
    char *result = (char *)malloc(keep_bytes + strlen(marker) + 1);
    if (!result) return strdup("");
    memcpy(result, content, keep_bytes);
    memcpy(result + keep_bytes, marker, strlen(marker) + 1);
    slermes_log(LOG_DEBUG, "todo_tool", "Truncated content from %zu to %zu chars", chars, limit);
    return result;
}

/* PoP: todo_tool__validate @ tools/todo_tool.py:_validate
 *
 * This did not exist in the C. LIVE Python, for one item:
 *   non-dict            -> {"id":"?","content":"(invalid item)","status":"pending"}
 *   id      = str(id).strip() or "?"
 *   content = str(content).strip();  EMPTY -> ValueError "Todo item '<id>' has empty or missing content.
 *             Each item must have a non-empty description."   (an error, not a default)
 *   status  = str(status).strip().lower(); unknown -> "pending"
 *   content passed through _cap_content
 *   parent  = str(parent or "").strip(); kept only if non-empty AND != item_id
 * The self-parent rule matters: an item naming itself as parent would otherwise be its own child in the
 * render tree. Returns malloc'd JSON, or NULL with *error_out set (caller frees both). */
char *todo_tool__validate(const char *json_item, char **error_out)
{
    if (error_out) *error_out = NULL;
    if (!json_item) return NULL;
    /* A dict is the only shape Python accepts here, and this libjson rejects bare scalars outright, so
     * decide on the first significant byte: anything that is not '{' is the non-dict placeholder. */
    const char *head = json_item;
    while (*head == ' ' || *head == '\t' || *head == '\n' || *head == '\r') head++;
    if (*head != '{') {
        return strdup("{\"id\":\"?\",\"content\":\"(invalid item)\",\"status\":\"pending\"}");
    }
    json_t *it = json_parse(json_item, NULL);
    if (!it) return NULL;

    if (it->type != JSON_OBJECT) {
        json_free(it);
        return strdup("{\"id\":\"?\",\"content\":\"(invalid item)\",\"status\":\"pending\"}");
    }

    const char *raw_id = json_string_value_safe(json_object_get(it, "id"));
    const char *raw_content = json_string_value_safe(json_object_get(it, "content"));
    const char *raw_status = json_string_value_safe(json_object_get(it, "status"));
    const char *raw_parent = json_string_value_safe(json_object_get(it, "parent"));

    char id[256];
    const char *s = raw_id ? raw_id : "";
    while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
    size_t n = strlen(s);
    while (n && (s[n-1] == ' ' || s[n-1] == '\t' || s[n-1] == '\n' || s[n-1] == '\r')) n--;
    if (n == 0) snprintf(id, sizeof(id), "?");
    else { if (n >= sizeof(id)) n = sizeof(id) - 1; memcpy(id, s, n); id[n] = '\0'; }

    char content[8192];
    const char *c = raw_content ? raw_content : "";
    while (*c == ' ' || *c == '\t' || *c == '\n' || *c == '\r') c++;
    size_t cn = strlen(c);
    while (cn && (c[cn-1] == ' ' || c[cn-1] == '\t' || c[cn-1] == '\n' || c[cn-1] == '\r')) cn--;
    if (cn == 0) {
        if (error_out) {
            size_t need = strlen(id) + 160;
            char *msg = (char *)malloc(need);
            if (msg) snprintf(msg, need,
                "Todo item '%s' has empty or missing content. Each item must have a non-empty description.", id);
            *error_out = msg;
        }
        json_free(it);
        return NULL;
    }
    if (cn >= sizeof(content)) cn = sizeof(content) - 1;
    memcpy(content, c, cn); content[cn] = '\0';

    char *capped = todo_tool__cap_content(content);

    char status[32];
    const char *st = raw_status ? raw_status : "pending";
    size_t sn = 0;
    while (*st && sn + 1 < sizeof(status)) { char ch = *st++; if (ch >= 'A' && ch <= 'Z') ch = (char)(ch - 'A' + 'a'); status[sn++] = ch; }
    status[sn] = '\0';
    char *b = status; while (*b == ' ' || *b == '\t') b++;
    size_t bl = strlen(b); while (bl && (b[bl-1] == ' ' || b[bl-1] == '\t')) bl--; b[bl] = '\0';
    int valid = strcmp(b, "pending") == 0 || strcmp(b, "in_progress") == 0 ||
                strcmp(b, "completed") == 0 || strcmp(b, "cancelled") == 0;

    char parent[256]; parent[0] = '\0';
    if (raw_parent) {
        const char *ps = raw_parent;
        while (*ps == ' ' || *ps == '\t') ps++;
        size_t pn = strlen(ps);
        while (pn && (ps[pn-1] == ' ' || ps[pn-1] == '\t')) pn--;
        if (pn && (pn != strlen(id) || strncmp(ps, id, pn) != 0)) {
            if (pn >= sizeof(parent)) pn = sizeof(parent) - 1;
            memcpy(parent, ps, pn); parent[pn] = '\0';
        }
    }

    json_t *out = json_object();
    json_object_set(out, "id", json_string(id));
    json_object_set(out, "content", json_string(capped ? capped : ""));
    json_object_set(out, "status", json_string(valid ? b : "pending"));
    if (parent[0]) json_object_set(out, "parent", json_string(parent));
    char *res = json_serialize(out);
    json_free(out);
    free(capped);
    json_free(it);
    return res;
}

/* PoP: todo_tool__dedupe_by_id @ tools/todo_tool.py:_dedupe_by_id */

/* Port of Python tools/todo_tool.py:_dedupe_by_id */
/* Remove duplicate items by ID, keeping the first occurrence. Returns new count. */
int todo_tool__dedupe_by_id(TodoItem *items, int count)
{
    /* LIVE Python:
     *     key  = str(item.get("id","")).strip() if isinstance(item, dict) else f"__invalid_{i}"
     *     last_index[key or "?"] = i
     *     return [todos[i] for i in sorted(last_index.values())]
     *
     * Two behaviours the old body got backwards:
     *   * the LAST occurrence of an id wins (it recorded the final index per key); the old loop kept
     *     the FIRST -- so for [a, b, a] Python answers [b, a] and the C answered [a, b], keeping the
     *     stale copy and dropping the freshly written one;
     *   * the key is the id with surrounding whitespace STRIPPED, and an empty key becomes "?" -- so
     *     " a" and "a " collapse together, and all empty-id items collapse into one.
     * Non-dict entries get synthetic keys in Python; here every entry is a struct, so the id rules
     * above are the whole contract.
     */
    if (count <= 0) return 0;

    char keys[MAX_ITEMS][MAX_ID_LEN];
    int last[MAX_ITEMS];
    for (int i = 0; i < count; i++) {
        const char *src = items[i].id;
        while (*src == ' ' || *src == '\t') src++;
        const char *end = src + strlen(src);
        while (end > src && (end[-1] == ' ' || end[-1] == '\t')) end--;
        size_t n = (size_t)(end - src);
        if (n >= sizeof(keys[0])) n = sizeof(keys[0]) - 1;
        if (n == 0) snprintf(keys[i], sizeof(keys[i]), "?");
        else { memcpy(keys[i], src, n); keys[i][n] = '\0'; }
        last[i] = -1;
    }
    for (int i = 0; i < count; i++) {
        int seen = -1;
        for (int j = 0; j < count; j++) if (strcmp(keys[i], keys[j]) == 0) seen = j;
        last[i] = seen;                       /* last index carrying this key */
    }
    int write = 0;
    for (int i = 0; i < count; i++) {
        if (last[i] != i) continue;           /* superseded by a later duplicate */
        if (write != i) items[write] = items[i];
        write++;
    }
    slermes_log(LOG_DEBUG, "todo_tool", "Deduped %d items to %d", count, write);
    return write;
}

/* PoP: tdt_normalize_order @ tools/todo_tool.py:_normalize_order */
/* Lift the active step ahead of any earlier unfinished placeholders.
 * Matches Python: find the first in_progress item; if there is a pending
 * item before it, move the active item to just before that pending one.
 * Reorders the in-memory store in place. No-op when there is no active
 * step or no earlier pending. */
void tdt_normalize_order(void) {
    if (!_items || _item_count <= 0) return;
    /* Python: `if any(item.get("parent") for item in items) or "in_progress" not in statuses: return items`.
     * The parent half is not cosmetic -- nested lists keep authored order because lifting the active step
     * would separate a subtask from its siblings. */
    for (int i = 0; i < _item_count; i++) if (_items[i].has_parent) return;
    int active_index = -1;
    for (int i = 0; i < _item_count; i++) {
        if (strcmp(_items[i].status, "in_progress") == 0) { active_index = i; break; }
    }
    if (active_index < 0) return;
    int pending_index = -1;
    for (int i = 0; i < active_index; i++) {
        if (strcmp(_items[i].status, "pending") == 0) { pending_index = i; break; }
    }
    if (pending_index < 0) return;
    TodoItem active = _items[active_index];
    /* shift [pending_index, active_index) right by one */
    for (int i = active_index; i > pending_index; i--) {
        _items[i] = _items[i - 1];
    }
    _items[pending_index] = active;
}

/* ── Fixture-shaped todo ports (batch 46) ──────────────────────────── */

/* PoP: todo46_normalize_order_json @ tools/todo_tool.py:TodoStore._normalize_order */
/* fx = {"items": [{"status": str, "parent": any}]} → "status[*],..." order render */
char *todo46_normalize_order_json(const json_t *fx) {
    const json_t *items = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "items") : NULL;
    size_t n = items && items->type == JSON_ARRAY ? items->c.count : 0;
    const char *statuses[64];
    bool parents[64];
    size_t m = n < 64 ? n : 64;
    for (size_t i = 0; i < m; i++) {
        const json_t *it = items->c.items[i];
        statuses[i] = "";
        parents[i] = false;
        if (it && it->type == JSON_OBJECT) {
            const json_t *sv = json_obj_get(it, "status");
            if (sv && sv->type == JSON_STRING && sv->str_val) statuses[i] = sv->str_val;
            const json_t *pv = json_obj_get(it, "parent");
            if (pv && pv->type != JSON_NULL &&
                !(pv->type == JSON_BOOL && !pv->bool_val) &&
                !(pv->type == JSON_STRING && pv->str_val && !pv->str_val[0]) &&
                !(pv->type == JSON_NUMBER && pv->num_val == 0))
                parents[i] = true;
        }
    }
    long long active = -1, first_pending = -1;
    bool any_parent = false, any_active = false;
    for (size_t i = 0; i < m; i++) {
        if (parents[i]) any_parent = true;
        if (strcmp(statuses[i], "in_progress") == 0) {
            any_active = true;
            if (active < 0) active = (long long)i;
        }
    }
    if (!any_parent && any_active) {
        for (long long i = 0; i < active; i++)
            if (strcmp(statuses[i], "pending") == 0) { first_pending = i; break; }
    }
    if (first_pending >= 0 && active > first_pending) {
        const char *ts = statuses[active];
        bool tp = parents[active];
        for (long long i = active; i > first_pending; i--) {
            statuses[i] = statuses[i - 1];
            parents[i] = parents[i - 1];
        }
        statuses[first_pending] = ts;
        parents[first_pending] = tp;
    }
    size_t cap = 4096, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    for (size_t i = 0; i < m; i++) {
        char *entry = NULL;
        asprintf(&entry, "%s%s%s", len ? "," : "", statuses[i], parents[i] ? "*" : "");
        size_t el = strlen(entry);
        if (len + el + 1 > cap) { cap = (len + el + 1) * 2 + 64; out = (char *)realloc(out, cap); }
        memcpy(out + len, entry, el);
        len += el;
        out[len] = '\0';
        free(entry);
    }
    return out;
}

/* PoP: todo46_has_items_json @ tools/todo_tool.py:TodoStore.has_items */
/* fx = {"items": [...]} */
bool todo46_has_items_json(const json_t *fx) {
    const json_t *items = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "items") : NULL;
    return items && items->type == JSON_ARRAY && items->c.count > 0;
}
