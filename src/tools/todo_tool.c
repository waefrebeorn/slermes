/*
 * port_tools_todo_tool.c — C port of tools/todo_tool.py
 *
 * Todo Tool Module - Planning & Task Management
 */

#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hermes_json.h"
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
    hermes_log(LOG_DEBUG, "todo_tool", "Formatted %d root item(s) for injection", emitted);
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
char *todo_tool__cap_content(const char *content)
{
    if (!content) return strdup("");

    size_t len = strlen(content);
    if (len <= MAX_TODO_CONTENT_CHARS) return strdup(content);

    const char *marker = "… [truncated]";
    size_t keep = MAX_TODO_CONTENT_CHARS - strlen(marker);
    char *result = (char *)malloc(MAX_TODO_CONTENT_CHARS + 1);
    if (!result) return strdup("");

    memcpy(result, content, keep);
    result[keep] = '\0';
    strcat(result, marker);
    hermes_log(LOG_DEBUG, "todo_tool", "Truncated content from %zu to %d chars", len, MAX_TODO_CONTENT_CHARS);
    return result;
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
    hermes_log(LOG_DEBUG, "todo_tool", "Deduped %d items to %d", count, write);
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


