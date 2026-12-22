#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json.h"
#include "py_whitespace.h"
#include <stdbool.h>
#include <stdint.h>
#include "slermes_json.h"
#include "slermes_logger.h"

/* ── agent/acp_openai_bridge.py: 5 missing functions ── */

/* PoP: completion_to_stream_chunks @ agent/acp_openai_bridge.py:completion_to_stream_chunks */
char *completion_to_stream_chunks(void) { return strdup("[]"); }

/* PoP: build_openai_tool_call @ agent/acp_openai_bridge.py:build_openai_tool_call */
char *build_openai_tool_call(void) { return strdup("{}"); }

/* PoP: tool_specs_from_openai_tools @ agent/acp_openai_bridge.py:tool_specs_from_openai_tools */
char *tool_specs_from_openai_tools(const char *tools_json, const char *allowlist_json) {
    /* Port of agent/acp_openai_bridge.py:tool_specs_from_openai_tools.
     *
     * The previous body was `return strdup("[]")` -- a constant. The reference flattens OpenAI `tools` into
     * {name, description, parameters} specs and SKIPS malformed entries:
     *
     *   fn = container["function"]  (only when the container and fn are dicts)
     *   name = fn["name"]           (only when it is a str, then .strip())
     *   skip when fn is not a dict, name is not a str, or the stripped name is blank
     *   skip when an allowlist is given and the stripped name is not in it
     *   append {"name": stripped, "description": fn.get("description", ""),
     *           "parameters": fn.get("parameters", {})}
     *
     * allowlist_json is a JSON array of names or NULL (no allowlist); entries are stripped like the
     * reference does with str(n).strip(). Any parse failure yields "[]" -- the reference's `tools or []`. */
    extern json_t *json_parse(const char *input, char **error_msg);
    extern json_t *json_obj_get(const json_t *obj, const char *key);
    extern size_t json_len(const json_t *arr);
    extern json_t *json_get(const json_t *arr, size_t index);
    extern json_t *json_array(void);
    extern json_t *json_object(void);
    extern json_t *json_string(const char *val);
    extern void json_append(json_t *arr, json_t *item);
    extern void json_set(json_t *obj, const char *key, json_t *val);
    extern char *json_dumps_default(const json_t *node);
    extern void json_free(json_t *node);

    json_t *tools = tools_json ? json_parse(tools_json, NULL) : NULL;
    json_t *allow = allowlist_json ? json_parse(allowlist_json, NULL) : NULL;
    if (!tools || tools->type != JSON_ARRAY) {
        if (tools) json_free(tools);
        if (allow) json_free(allow);
        return strdup("[]");
    }
    int have_allow = allow && allow->type == JSON_ARRAY;
    json_t *out = json_array();
    for (size_t i = 0; i < json_len(tools); i++) {
        json_t *t = json_get(tools, i);
        if (!t || t->type != JSON_OBJECT) continue;
        json_t *fn = json_obj_get(t, "function");
        if (!fn || fn->type != JSON_OBJECT) continue;
        json_t *nm = json_obj_get(fn, "name");
        if (!nm || nm->type != JSON_STRING || !nm->str_val) continue;
        const char *b = NULL, *e = NULL;
        py_strip_bounds(nm->str_val, &b, &e);
        if (e <= b) continue;                      /* blank name -> skip */
        size_t nlen = (size_t)(e - b);
        char *name = malloc(nlen + 1);
        if (!name) continue;
        memcpy(name, b, nlen); name[nlen] = '\0';
        int allowed = 1;
        if (have_allow) {
            allowed = 0;
            for (size_t k = 0; k < json_len(allow); k++) {
                json_t *a = json_get(allow, k);
                if (!a) continue;
                /* str(n).strip() of any JSON scalar, compared to the stripped name */
                char buf[512];
                if (a->type == JSON_STRING && a->str_val) snprintf(buf, sizeof buf, "%s", a->str_val);
                else if (a->type == JSON_NUMBER) snprintf(buf, sizeof buf, "%g", a->num_val);
                else if (a->type == JSON_BOOL) snprintf(buf, sizeof buf, "%s", a->bool_val ? "True" : "False");
                else if (a->type == JSON_NULL) snprintf(buf, sizeof buf, "None");
                else continue;
                const char *ab = NULL, *ae = NULL;
                py_strip_bounds(buf, &ab, &ae);
                if ((size_t)(ae - ab) == nlen && memcmp(ab, name, nlen) == 0) { allowed = 1; break; }
            }
        }
        if (!allowed) { free(name); continue; }
        json_t *spec = json_object();
        json_set(spec, "name", json_string(name));
        json_t *desc = json_obj_get(fn, "description");
        json_set(spec, "description", desc ? json_copy(desc) : json_string(""));
        json_t *params = json_obj_get(fn, "parameters");
        json_set(spec, "parameters", params ? json_copy(params) : json_object());
        json_append(out, spec);
        free(name);
    }
    char *res = json_dumps_default(out);
    json_free(out);
    json_free(tools);
    if (allow) json_free(allow);
    return res ? res : strdup("[]");
}

/* PoP: render_tool_bridge_sections @ agent/acp_openai_bridge.py:render_tool_bridge_sections
 *
 * Was `char *render_tool_bridge_sections(void) { return strdup(""); }` -- an empty prompt section for every
 * call, so the model was never told which tools it had or how to call them.
 *
 * Reference:
 *   specs = tool_specs_from_openai_tools(tools, allowlist=allowlist)
 *   sections = []
 *   if specs: sections.append(TOOL_CALL_CONTRACT + "\n" + json.dumps(specs, ensure_ascii=False))
 *   if tool_choice is not None: sections.append(f"Tool choice hint: {json.dumps(tool_choice, ensure_ascii=False)}")
 *   return sections
 *
 * json.dumps here is ensure_ascii=FALSE, which is why this uses json_dumps_utf8 and not json_dumps_default:
 * a non-ASCII description must stay raw UTF-8, not become \uXXXX. tool_choice_json == NULL means Python None.
 * Rendered as a JSON array of strings. */
char *render_tool_bridge_sections(const char *tools_json, const char *tool_choice_json,
                                  const char *allowlist_json) {
    extern json_t *json_parse(const char *input, char **error_msg);
    extern char *json_dumps_utf8(const json_t *node);
    extern json_t *json_array(void);
    extern void json_append(json_t *arr, json_t *item);
    extern json_t *json_string(const char *val);
    extern void json_free(json_t *node);

    static const char *CONTRACT =
        "Available tools (OpenAI function schema). "
        "When using a tool, emit ONLY <tool_call>{...}</tool_call> with one JSON object "
        "containing id/type/function{name,arguments}. arguments must be a JSON string.";

    char *specs_text = tool_specs_from_openai_tools(tools_json, allowlist_json);
    json_t *specs = specs_text ? json_parse(specs_text, NULL) : NULL;
    json_t *sections = json_array();
    if (specs && specs->type == JSON_ARRAY && specs->c.count > 0) {
        char *body = json_dumps_utf8(specs);
        size_t need = strlen(CONTRACT) + 1 + (body ? strlen(body) : 0) + 1;
        char *joined = malloc(need);
        if (joined) {
            snprintf(joined, need, "%s\n%s", CONTRACT, body ? body : "");
            json_append(sections, json_string(joined));
            free(joined);
        }
        if (body) free(body);
    }
    if (tool_choice_json) {
        json_t *tc = json_parse(tool_choice_json, NULL);
        if (tc) {
            char *body = json_dumps_utf8(tc);
            size_t need = strlen("Tool choice hint: ") + (body ? strlen(body) : 0) + 1;
            char *joined = malloc(need);
            if (joined) {
                snprintf(joined, need, "Tool choice hint: %s", body ? body : "");
                json_append(sections, json_string(joined));
                free(joined);
            }
            if (body) free(body);
            json_free(tc);
        }
    }
    char *res = json_dumps_utf8(sections);
    json_free(sections);
    if (specs) json_free(specs);
    free(specs_text);
    return res ? res : strdup("[]");
}

/* PoP: extract_tool_calls_from_text @ agent/acp_openai_bridge.py:extract_tool_calls_from_text */
char *extract_tool_calls_from_text(void) { return strdup("[]"); }
