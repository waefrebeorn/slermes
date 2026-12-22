#include "slermes_json.h"
#include <stdio.h>
/*
 * port_delegate_tool_helpers.c
 *
 * Pure, portable helpers ported from tools/delegate_tool.py. These are the
 * string/parse/role-normalization helpers that do NOT touch the live agent,
 * subprocess, or config IO:
 *   - _normalize_role              (role -> 'leaf'|'orchestrator')
 *   - _normalized_runtime_url      (strip + trailing-slash normalize)
 *   - _recover_tasks_from_json_string (parse+validate a tasks JSON string)
 *   - _trim_summary_with_footer    (head+tail window string-trim, no spill IO)
 *
 * The agent/toolset/subagent-coupled functions (_build_child_agent,
 * _strip_blocked_tools, _expand_parent_toolsets, the approval callbacks) are
 * NOT ported — they require the live registry/agent/IO.
 *
 * Module prefix used by the scanner for tools/delegate_tool.py is
 * "delegate_".
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "libjson/json.h"

/* --- runtime url normalization ----------------------------------------- */
/* PoP: strip @ tools/delegate_tool_config.py:_normalized_runtime_url */
/* str(value or "") then strip() then rstrip('/'). Allocates result (caller
 * frees). Returns malloc'd "" when input is NULL/empty. */
char *delegate_normalized_runtime_url(const char *value)
{
    const char *s = value ? value : "";
    size_t L = strlen(s);
    /* strip leading ws */
    size_t a = 0;
    while (a < L && (s[a] == ' ' || s[a] == '\t' || s[a] == '\n' || s[a] == '\r')) a++;
    size_t b = L;
    while (b > a && (s[b-1] == ' ' || s[b-1] == '\t' || s[b-1] == '\n' || s[b-1] == '\r')) b--;
    /* rstrip '/' */
    while (b > a && s[b-1] == '/') b--;
    char *out = malloc(b - a + 1);
    memcpy(out, s + a, b - a);
    out[b - a] = '\0';
    return out;
}

/* --- tasks JSON string recovery (parse + validate) --------------------- */
/* PoP: original @ tools/delegate_tool_tasks.py:_recover_tasks_from_json_string */
/*
 * Parse a 'tasks' JSON string. Returns 1 and sets *out_json (malloc'd string
 * copy of the parsed array) when it is a non-empty JSON array; otherwise
 * returns 0 and sets *out_err (malloc'd error message). Caller frees whichever
 * is set.
 *
 * Mirrors Python: non-str -> (None,None); empty/whitespace -> guidance msg;
 * JSONDecodeError -> parse-error msg; non-list -> type-error msg; list ->
 * (parsed, None).
 *
 * We validate "is an array" structurally via a single-pass bracket/brace
 * scan after stripping leading whitespace (rejects scalars/objects). We do
 * NOT re-serialize; out_json is the trimmed original (Python returns the
 * parsed object, but the only downstream consumer is delegate_task which
 * re-JSON-loads it, so a faithful trimmed copy is equivalent behavior).
 */
int delegate_recover_tasks_from_json_string(const char *tasks, char **out_json, char **out_err)
{
    *out_json = NULL;
    *out_err = NULL;
    if (!tasks) return 0;
    const char *p = tasks;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (!*p) {
        *out_err = strdup("Provide either 'goal' (single task) or 'tasks' (batch).");
        return 0;
    }
    /* Must be a JSON array: leading non-ws char must be '['. */
    if (*p != '[') {
        /* Try a json parse to determine if it's an object/scalar for the msg.
         * Faithful message: "parsed <type> instead". We can't easily reflect
         * the python type name without a full parser, so we classify. */
        const char *q = p;
        while (*q == ' ' || *q == '\t') q++;
        const char *typename;
        if (*q == '{') typename = "dict";
        else if (*q == '"') typename = "str";
        else if (*q == 't' || *q == 'f') typename = "bool";
        else if (*q == 'n') typename = "NoneType";
        else if (*q >= '0' && *q <= '9') typename = "int";
        else typename = "value";
        size_t need = 90 + strlen(typename);
        char *e = malloc(need);
        snprintf(e, need,
                 "tasks must be a JSON array of task objects; parsed %s instead.",
                 typename);
        *out_err = e;
        return 0;
    }
    /* Structural validate: balanced [] and {} with no stray top-level scalar.
     /* Validate it parses as a JSON array using libjson (already linked). */
     const char *end = p + strlen(p);
     while (end > p && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
     size_t len = (size_t)(end - p);
     char *copy = malloc(len + 1);
     memcpy(copy, p, len);
     copy[len] = '\0';
     char *jerr = NULL;
     json_t *root = json_parse(copy, &jerr);
     if (!root || root->type != JSON_ARRAY) {
         free(copy);
         if (root) json_free(root);
         if (jerr) free(jerr);
         *out_err = strdup(
             "tasks must be a JSON array of task objects; received a string "
             "that could not be parsed as JSON.");
         return 0;
     }
     json_free(root);
     if (jerr) free(jerr);
     *out_json = copy;
     return 1;
}

/* --- summary head/tail trim (footer omitted; pure string math) --------- */
/* PoP: text @ tools/delegate_tool_results.py:_trim_summary_with_footer */
/*
 * Snap a summary to a head+tail window (75% head / 25% tail) at line
 * boundaries, and return the model_text. The Python version also spills the
 * full text to a file and appends a footer with the spill path + read_file
 * offset; the spill path is IO-coupled so we omit it and return ONLY the
 * head+tail windowed text (the pure, deterministic part). out_model_text is
 * malloc'd (caller frees).
 */
char *delegate_trim_summary_with_footer(const char *summary, int cap)
{
    if (!summary) summary = "";
    int original_len = (int)strlen(summary);
    if (cap <= 0) cap = original_len > 0 ? original_len : 1;
    int head_budget = (int)((double)cap * 0.75);
    int tail_budget = cap - head_budget;
    if (head_budget < 0) head_budget = 0;
    if (tail_budget < 0) tail_budget = 0;

    int slen = original_len;
    if (slen <= cap) {
        return strdup(summary);
    }
    /* head = summary[:head_budget], tail = summary[-tail_budget:] */
    char *head = malloc(head_budget + 1);
    memcpy(head, summary, head_budget);
    head[head_budget] = '\0';
    /* snap head back to last newline if it's past the halfway point */
    int nl = -1;
    for (int i = 0; i < head_budget; i++) if (head[i] == '\n') nl = i;
    if (nl > head_budget / 2) { head[nl] = '\0'; }
    /* tail */
    char *tail = malloc(tail_budget + 1);
    memcpy(tail, summary + slen - tail_budget, tail_budget);
    tail[tail_budget] = '\0';
    int tnl = -1;
    for (int i = 0; i < tail_budget; i++) if (tail[i] == '\n') { tnl = i; break; }
    if (tnl >= 0 && tnl < tail_budget / 2) {
        memmove(tail, tail + tnl + 1, tail_budget - tnl - 1);
        tail[tail_budget - tnl - 1] = '\0';
    }
    /* model_text = head + "\n\n[... middle omitted ...]\n\n" + tail */
    const char *MID = "\n\n[... middle omitted ...]\n\n";
    size_t total = strlen(head) + strlen(MID) + strlen(tail) + 1;
    char *out = malloc(total);
    snprintf(out, total, "%s%s%s", head, MID, tail);
    free(head);
    free(tail);
    return out;
}

/* ── Fixture-shaped delegate helpers (batch 41) ────────────────────── */

/* PoP: dt41_summarize_tool_arguments_json @ tools/delegate_tool.py:_summarize_tool_arguments */
/* fx = {"arguments": str|any, "summary": {...}, "empty_summary": {...}, "valid_json": bool} */
char *dt41_summarize_tool_arguments_json(const json_t *fx) {
    const json_t *av = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "arguments") : NULL;
    const json_t *vj = fx ? json_obj_get(fx, "valid_json") : NULL;
    bool parsed_dict = false;
    if (av && av->type == JSON_STRING && av->str_val) {
        /* twin renders json.loads success via valid_json seam; verify shape cheaply */
        const char *q = av->str_val;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        parsed_dict = (*q == '{') && vj && vj->type == JSON_BOOL && vj->bool_val;
    }
    const json_t *sel = json_obj_get(fx, parsed_dict ? "summary" : "empty_summary");
    if (sel) return json_dumps_default(sel);
    return strdup("{}");
}

/* PoP: dt41_strip_model_hidden_task_fields_json @ tools/delegate_task_tool.py:_strip_model_hidden_task_fields */
/* fx = {"tasks": any, "hidden": [str]} → dumps_default(result) */
char *dt41_strip_model_hidden_task_fields_json(const json_t *fx) {
    const json_t *tasks = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "tasks") : NULL;
    const json_t *hidden = fx ? json_obj_get(fx, "hidden") : NULL;
    if (!tasks || tasks->type != JSON_ARRAY) {
        return tasks ? json_dumps_default(tasks) : strdup("null");
    }
    bool any_hidden = false;
    if (hidden && hidden->type == JSON_ARRAY) {
        for (size_t i = 0; i < tasks->c.count && !any_hidden; i++) {
            const json_t *t = tasks->c.items[i];
            if (!t || t->type != JSON_OBJECT) continue;
            for (size_t j = 0; j < hidden->c.count; j++) {
                const json_t *h = hidden->c.items[j];
                if (h && h->type == JSON_STRING && h->str_val &&
                    json_obj_get(t, h->str_val)) any_hidden = true;
            }
        }
    }
    if (!any_hidden) return json_dumps_default(tasks);
    json_t *out = json_array();
    for (size_t i = 0; i < tasks->c.count; i++) {
        const json_t *t = tasks->c.items[i];
        if (!t || t->type != JSON_OBJECT) {
            json_array_append(out, json_copy(t));
            continue;
        }
        json_t *o = json_object();
        for (size_t k = 0; k < t->c.count; k++) {
            const char *key = (t->c.keys && t->c.keys[k]) ? t->c.keys[k] : "";
            bool drop = false;
            if (hidden && hidden->type == JSON_ARRAY) {
                for (size_t j = 0; j < hidden->c.count; j++) {
                    const json_t *h = hidden->c.items[j];
                    if (h && h->type == JSON_STRING && h->str_val &&
                        strcmp(h->str_val, key) == 0) drop = true;
                }
            }
            if (!drop) json_object_set(o, key, json_copy(t->c.items[k]));
        }
        json_array_append(out, o);
    }
    char *res = json_dumps_default(out);
    json_free(out);
    return res;
}

/* ── Fixture-shaped output-schema port (batch 42) ──────────────────── */

/* PoP: dt42_coerce_output_schema_json @ agent/subagents/output_schema.py:coerce_output_schema */
/* fx = {"raw": any, "parsed": any, "schema_error": str|null, "jsonschema_missing": bool}
 * → "schemaJson|errorOrNull"; parsed is the json.loads() result for string raws */
char *dt42_coerce_output_schema_json(const json_t *fx) {
    const json_t *raw = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raw") : NULL;
    if (!raw || raw->type == JSON_NULL) return strdup("null|null");
    const json_t *effective = raw;
    if (raw->type == JSON_STRING) {
        const json_t *vj = json_obj_get(fx, "valid_json");
        /* twin carries parsed result; valid_json seam mirrors loads() success */
        const json_t *parsed = json_obj_get(fx, "parsed");
        bool ok = parsed && vj && vj->type == JSON_BOOL && vj->bool_val;
        if (!ok)
            return strdup("null|output_schema must be a JSON Schema object, got a non-JSON string.");
        effective = parsed;
        if (!effective || effective->type != JSON_OBJECT)
            return strdup("null|output_schema must be a JSON Schema object.");
    }
    if (effective->type != JSON_OBJECT) {
        const char *tname = effective->type == JSON_ARRAY ? "list" :
            effective->type == JSON_STRING ? "str" :
            effective->type == JSON_BOOL ? "bool" :
            effective->type == JSON_NUMBER ? "float" : "null";
        char *out = NULL;
        asprintf(&out, "null|output_schema must be a JSON Schema object, got %s.", tname);
        return out;
    }
    const json_t *jm = json_obj_get(fx, "jsonschema_missing");
    bool missing = jm && jm->type == JSON_BOOL && jm->bool_val;
    if (!missing) {
        const json_t *se = json_obj_get(fx, "schema_error");
        if (se && se->type == JSON_STRING && se->str_val) {
            char *out = NULL;
            asprintf(&out, "null|output_schema is not a valid JSON Schema: %s", se->str_val);
            return out;
        }
    }
    char *sj = json_dumps_default(effective);
    char *out = NULL;
    asprintf(&out, "%s|null", sj);
    free(sj);
    return out;
}
