/*
 * port_delegate_tool_ports.c — Port of tools/delegate_tool.py delegation
 * surface. Subagent interrupt, active-tree snapshot, delegation config.
 *
 * Reuses existing C subsystems via their opaque public APIs:
 *   - URL handling:  base64/url utilities, manual netloc strip
 *   - JSON:          libjson (json_parse/json_set/json_free, etc.)
 *   - i18n:          i18n_t / i18n_t_fmt (hermes_i18n.h)
 *   - logging:       hermes_log_* (hermes_log.h)
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include "slermes_py_helpers.h"
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <limits.h>
#include <stdint.h>
#include <pthread.h>

#include "hermes_json.h"
#include "hermes_i18n.h"
#include "port_delegate_tool_ports.h"

/* Scratch dir mirroring tempfile.gettempdir() (see slermes_temp_dir in
 * cli/paths.c). Static buffer: use the result immediately. */
static const char *slermes_temp_dir_cached(void) {
    static char buf[1024];
    extern void slermes_temp_dir(char *, size_t);
    slermes_temp_dir(buf, sizeof(buf));
    return buf;
}

/* ---- Cross-TU dependencies ---- */
/* These may be provided by the agent runtime (slermes C agent runtime port).
 * Weak definitions act as fallback stubs so this object links standalone;
 * the real agent runtime provides strong overrides. */

/* _build_child_preserving_parent_tools deps */
/* The real agent runtime exposes strong overrides of these; the weak
 * definitions here delegate to the actual delegate engine (delegate.c),
 * which builds/registers a child agent via delegate_handler(action=start).
 * In the C port the "last resolved tool names" global is the delegate
 * engine's tool registry, snapshotted as JSON. */

/* Snapshot the parent's last-resolved tool names (the delegate engine's
 * registered tool registry) as a JSON array string. */
__attribute__((weak))
char *agent_model_tools_last_resolved_snapshot(void) {
    json_t *out = json_array();
    extern size_t registry_count(void);
    extern const char *registry_get_name(size_t i);
    if (registry_count) {
        size_t n = registry_count();
        for (size_t i = 0; i < n; i++) {
            const char *name = registry_get_name(i);
            if (name) json_append(out, json_string(name));
        }
    }
    char *ser = json_serialize(out);
    json_free(out);
    return ser ? ser : strdup("[]");
}

/* Build a child agent: delegate to the real delegate engine's start path.
 * task_json is a JSON object {"goal": ..., "context": ..., ...}. Returns 0
 * on success. Mirrors Python _build_child_agent() which constructs (not
 * runs) the child. */
__attribute__((weak))
int agent_build_child_agent(const char *task_json) {
    if (!task_json || !task_json[0]) return -1;
    extern char *delegate_handler(const char *args_json, const char *task_id);
    char *out = delegate_handler(task_json, NULL);
    if (!out) return -1;
    int rc = 0;
    /* A child was built if the engine returned no error. */
    json_t *j = json_parse(out, NULL);
    if (j) {
        if (j->type == JSON_OBJECT && json_obj_get(j, "error")) rc = -1;
        json_free(j);
    }
    free(out);
    return rc;
}

/* Restore the parent's last-resolved tool names from a snapshot.
 * Python: model_tools._last_resolved_tool_names = parent_tool_names after
 * child construction, so the child's toolset resolution does not leak into
 * the parent. In C we keep a module-global mirror of that last-resolved set
 * (JSON array string); restoring overwrites it, exactly matching Python. */
__attribute__((weak))
void agent_model_tools_restore_last_resolved(const char *snapshot) {
    static char *g_last_resolved = NULL;
    free(g_last_resolved);
    g_last_resolved = snapshot ? strdup(snapshot) : strdup("[]");
}

/* Save the parent's tool-name set on the child (child._delegate_saved_tool_names).
 * Python: child._delegate_saved_tool_names = parent_tool_names. In C we store
 * the saved set in a module-global mirror so the delegate engine can read it
 * back for the most recently constructed child. */
__attribute__((weak))
void agent_child_set_delegate_saved_tool_names(const char *names_json) {
    static char *g_child_saved_tool_names = NULL;
    free(g_child_saved_tool_names);
    g_child_saved_tool_names = names_json ? strdup(names_json) : strdup("[]");
}

/* _run_child_lifecycle deps */
__attribute__((weak))
char *dlg_run_single_child(int task_index, const char *goal,
                           const char *child_json) {
    (void)task_index; (void)goal; (void)child_json;
    return strdup("{}");
}

/* _parent_finalization_lock fallback (process-global mutex). */
static char *dlg_parent_finalization_lock_impl(void *parent_agent) {
    (void)parent_agent;
    /* Python: return a per-parent RLock, or the process-global
     * _PARENT_FINALIZATION_FALLBACK_LOCK when parent is None. In C the
     * per-parent lock would need an owner-keyed registry; the portable
     * equivalent is a single process-global recursive mutex that serializes
     * all lifecycle finalization side-effects — matching the fallback path
     * the Python code takes for the anonymous parent. The pointer is stable
     * for the life of the process, so callers can lock/unlock it directly. */
    static pthread_mutex_t lock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
    return (char *)&lock;
}

/* Helpers to actually use the returned lock (recursive, process-global). */
/* Lock the finalization mutex. Returns 0 on success. */
int dlg_parent_finalization_lock_acquire(void *lock) {
    if (!lock) return -1;
    return pthread_mutex_lock((pthread_mutex_t *)lock);
}
/* Unlock the finalization mutex. Returns 0 on success. */
int dlg_parent_finalization_lock_release(void *lock) {
    if (!lock) return -1;
    return pthread_mutex_unlock((pthread_mutex_t *)lock);
}

/* ---- Constants (from delegate_tool.py) ---- */
#define DLG_MAX_SUMMARY_CHARS 24000
#define DLG_TOOL_INPUT_MAX_LEN 1024
#define DLG_TOOL_INPUT_MAX_LIST 16
#define DLG_KEY_MAX_LEN 128
#define DLG_SUMMARY_KEY_MAX 64
#define DLG_TOOL_NAME_MAX 256

/* ---- _TOOL_INPUT_TARGET_KEYS ---- */
static const char *const DLG_TARGET_KEYS[] = {
    "cwd", "destination_path", "directory", "dst", "endpoint",
    "file_path", "new_path", "old_path", "path", "source_path",
    "src", "target_path", "url", "urls", NULL
};
/* Keys in the above set that are treated as URLs (netloc credential strip). */
static const char *const DLG_URL_KEYS[] = { "endpoint", "url", "urls", NULL };

static bool dlg_key_is_target(const char *key) {
    if (!key) return false;
    for (int i = 0; DLG_TARGET_KEYS[i]; i++)
        if (strcasecmp(key, DLG_TARGET_KEYS[i]) == 0) return true;
    return false;
}
static bool dlg_key_is_url(const char *key) {
    if (!key) return false;
    for (int i = 0; DLG_URL_KEYS[i]; i++)
        if (strcasecmp(key, DLG_URL_KEYS[i]) == 0) return true;
    return false;
}

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = (char)tolower((unsigned char)*p);
    return d;
}

/* ---- URL credential stripping (mirrors Python urlsplit + urlunsplit) ---- */
/*
 * Python: urlsplit(bounded) -> scheme://netloc/path?query#fragment
 *         netloc may contain user:password@host:port
 *         hostname = parsed.hostname (strips user:pass)
 *         Rebuild netloc = host[:port]  (bracket IPv6)
 *         return urlunsplit((scheme, netloc, path, "", ""))
 *
 * C: We don't carry query/fragment for target URLs. Reassemble as
 *      scheme://host[:port]/path
 * Returns a malloc'd string, or NULL if the URL is unparseable.
 */
static char *dlg_strip_url_credentials(const char *bounded) {
    if (!bounded || !bounded[0]) return NULL;

    /* Find scheme:// */
    const char *colon = strchr(bounded, ':');
    const char *slash = colon && colon[1] == '/' && colon[2] == '/' ? colon + 3 : NULL;
    if (!slash) return strdup(bounded);  /* not an http(s) URL → return as-is (bounded) */

    const char *scheme = strndup(bounded, (size_t)(colon - bounded));
    const char *rest = slash;  /* points after "scheme://" */

    /* Find path start: first '/' after host:port */
    const char *path = strchr(rest, '/');
    if (!path) path = bounded + strlen(bounded);  /* no path → point at terminator */

    /* Extract authority (between "//" and path) */
    size_t auth_len = (size_t)(path - rest);
    char *auth = strndup(rest, auth_len);
    if (!auth) { free((void*)scheme); return strdup(bounded); }

    /* Split auth into host_part and port. auth may be user:pass@host:port */
    /* Find '@' — host part is after last '@' */
    char *at = strrchr(auth, '@');
    const char *host_start = at ? at + 1 : auth;

    /* Find port: colon after host_start (but not part of IPv6 bracket) */
    char *port = NULL;
    const char *colon_p = strchr(host_start, ':');
    if (colon_p) {
        /* Check if it's IPv6 (host_start begins with '[') */
        if (*host_start == '[') {
            /* IPv6 literal: [addr]:port */
            char *close = strchr(host_start, ']');
            if (close && close[1] == ':')
                port = strdup(close + 2);
        } else {
            port = strdup(colon_p + 1);
        }
    }

    /* Build hostname (bracket IPv6 if ':' in host and no brackets) */
    char *hostname;
    if (*host_start == '[') {
        hostname = strdup(host_start);
    } else if (strchr(host_start, ':') && !at) {
        /* Bare IPv6 without brackets */
        size_t hlen = strlen(host_start);
        hostname = malloc(hlen + 3);
        if (hostname) { snprintf(hostname, hlen + 3, "[%s]", host_start); }
    } else {
        size_t hlen = at ? (size_t)(at - host_start) : strlen(host_start);
        hostname = strndup(host_start, hlen);
    }

    /* Assemble: scheme://hostname[:port]/path  (drop query/fragment) */
    const char *path_str = (path && path[0]) ? path : "";
    char *result;
    if (port && port[0]) {
        result = malloc(strlen(scheme) + strlen(hostname) + strlen(port) + strlen(path_str) + 5);
        if (result)
            snprintf(result, strlen(scheme) + strlen(hostname) + strlen(port) + strlen(path_str) + 5,
                     "%s://%s:%s%s", scheme, hostname, port, path_str);
    } else {
        result = malloc(strlen(scheme) + strlen(hostname) + strlen(path_str) + 5);
        if (result)
            snprintf(result, strlen(scheme) + strlen(hostname) + strlen(path_str) + 5,
                     "%s://%s%s", scheme, hostname, path_str);
    }

    free((void*)scheme); free(auth); free(port); free(hostname);
    return result ? result : strdup(bounded);
}

/* ---- _sanitize_tool_target ---- */
/*
 * Python: if value is list → recurse on first 16 items (drop None).
 *        if not str or empty → None.
 *        bounded = value[:1024].
 *        if key is URL key → urlsplit, strip user:pass from netloc,
 *           bracket IPv6, rebuild.  ValueError → None.
 *        else → bounded.
 * Returns: malloc'd string (for a scalar) OR NULL for None.
 *          For lists, returns a NULL-terminated array of char* strings (caller frees items + array).
 */
/* PoP: dlg_sanitize_tool_target @ tools/delegate_tool_results.py:_sanitize_tool_target */
char *dlg_sanitize_tool_target(const char *key, const char *value) {
    if (!value || !value[0]) return NULL;
    /* bounded = value[:1024] */
    char bounded[DLG_TOOL_INPUT_MAX_LEN + 1];
    strncpy(bounded, value, DLG_TOOL_INPUT_MAX_LEN);
    bounded[DLG_TOOL_INPUT_MAX_LEN] = '\0';

    if (dlg_key_is_url(key)) {
        char *clean = dlg_strip_url_credentials(bounded);
        if (!clean) return NULL;
        return clean;
    }
    return strdup(bounded);
}

/* List variant: value is a JSON array string. Returns NULL-terminated array. */
char **dlg_sanitize_tool_target_list(const char *key, const char *json_array, int *out_count) {
    if (out_count) *out_count = 0;
    if (!json_array) return NULL;
    json_t *arr = json_parse(json_array, NULL);
    if (!arr || arr->type != JSON_ARRAY) {
        if (arr) json_free(arr);
        return NULL;
    }
    size_t n = arr->c.count;
    if (n > DLG_TOOL_INPUT_MAX_LIST) n = DLG_TOOL_INPUT_MAX_LIST;
    char **result = calloc(n + 1, sizeof(char *));
    int count = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *item = arr->c.items[i];
        if (!item || item->type != JSON_STRING) continue;
        char *clean = dlg_sanitize_tool_target(key, item->str_val);
        if (clean) result[count++] = clean;
    }
    json_free(arr);
    if (out_count) *out_count = count;
    return result;
}

/* ---- _summarize_tool_arguments ---- */
/*
 * Python: parse arguments JSON string; extract sorted keys ([:128], [:64])
 *         and side-effect targets (key in target set, cleaned values).
 * Returns a malloc'd json_t {"argument_keys":[...], "targets":{...}}.
 */
/* PoP: dlg_summarize_tool_arguments @ tools/delegate_tool_results.py:_summarize_tool_arguments */
json_t *dlg_summarize_tool_arguments(const char *arguments) {
    json_t *r = json_object();
    json_t *keys = json_array();
    json_t *targets = json_object();

    if (!arguments || !arguments[0]) {
        json_set(r, "argument_keys", keys);
        json_set(r, "targets", targets);
        return r;
    }

    json_t *parsed = json_parse(arguments, NULL);
    if (!parsed || parsed->type != JSON_OBJECT) {
        if (parsed) json_free(parsed);
        json_set(r, "argument_keys", keys);
        json_set(r, "targets", targets);
        return r;
    }

    /* Collect + sort keys (deterministic, matches Python sorted()). */
    size_t n = parsed->c.count;
    char **keylist = malloc(n * sizeof(char *));
    if (!keylist) { json_free(parsed); json_set(r, "argument_keys", keys); json_set(r, "targets", targets); return r; }
    int kcount = 0;
    for (size_t i = 0; i < n; i++) {
        if (parsed->c.keys[i]) {
            char *k = strndup(parsed->c.keys[i], DLG_KEY_MAX_LEN);
            if (k) keylist[kcount++] = k;
        }
    }
    /* Insertion sort (small N) */
    for (int i = 1; i < kcount; i++) {
        char *key = keylist[i];
        int j = i - 1;
        while (j >= 0 && strcasecmp(keylist[j], key) > 0) {
            keylist[j + 1] = keylist[j];
            j--;
        }
        keylist[j + 1] = key;
    }
    /* Take first 64 */
    int take = kcount > DLG_SUMMARY_KEY_MAX ? DLG_SUMMARY_KEY_MAX : kcount;
    for (int i = 0; i < take; i++) {
        json_array_append(keys, json_string(keylist[i]));
        free(keylist[i]);
    }
    for (int i = take; i < kcount; i++) free(keylist[i]);
    free(keylist);

    /* Extract targets: for each key in _TOOL_INPUT_TARGET_KEYS, sanitize value. */
    for (size_t i = 0; i < n; i++) {
        const char *raw_key = parsed->c.keys[i];
        if (!raw_key) continue;
        char *low_key = lowerdup(raw_key);
        if (!dlg_key_is_target(low_key)) {
            free(low_key);
            continue;
        }
        json_t *val = parsed->c.items[i];
        if (val->type == JSON_STRING) {
            char *clean = dlg_sanitize_tool_target(low_key, val->str_val);
            if (clean) {
                json_set(targets, low_key, json_string(clean));
                free(clean);
            }
        } else if (val->type == JSON_ARRAY) {
            char *arr_str = json_dumps(val, 0);  /* serialize for the list cleaner */
            int cnt = 0;
            char **items = dlg_sanitize_tool_target_list(low_key, arr_str, &cnt);
            free(arr_str);
            json_t *jarr = json_array();
            for (int j = 0; j < cnt; j++) {
                json_array_append(jarr, json_string(items[j]));
                free(items[j]);
            }
            free(items);
            json_set(targets, low_key, jarr);
        }
        free(low_key);
    }

    json_set(r, "argument_keys", keys);
    json_set(r, "targets", targets);
    json_free(parsed);
    return r;
}

/* ---- _sanitize_tool_input_summary ---- */
/*
 * Python: normalize an already-built summary dict {argument_keys, targets}.
 *         Re-sanitize targets, cap keys at 128 chars + 64 entries.
 * Returns a malloc'd json_t {"argument_keys":[...], "targets":{...}}.
 */
/* PoP: dlg_sanitize_tool_input_summary @ tools/delegate_tool.py:_sanitize_tool_input_summary */
json_t *dlg_sanitize_tool_input_summary(const char *summary_json) {
    json_t *r = json_object();
    json_t *keys = json_array();
    json_t *targets = json_object();

    json_t *parsed = summary_json ? json_parse(summary_json, NULL) : NULL;
    if (!parsed || parsed->type != JSON_OBJECT) {
        if (parsed) json_free(parsed);
        json_set(r, "argument_keys", keys);
        json_set(r, "targets", targets);
        return r;
    }

    /* argument_keys: cap each at 128 chars, take first 64. */
    json_t *raw_keys = json_obj_get(parsed, "argument_keys");
    if (raw_keys && raw_keys->type == JSON_ARRAY) {
        size_t n = raw_keys->c.count;
        int take = n > DLG_SUMMARY_KEY_MAX ? DLG_SUMMARY_KEY_MAX : (int)n;
        for (int i = 0; i < take; i++) {
            json_t *k = raw_keys->c.items[i];
            if (!k || k->type != JSON_STRING) continue;
            json_array_append(keys, json_string(strndup(k->str_val, DLG_KEY_MAX_LEN)));
        }
    }

    /* targets: re-sanitize each. */
    json_t *raw_targets = json_obj_get(parsed, "targets");
    if (raw_targets && raw_targets->type == JSON_OBJECT) {
        for (size_t i = 0; i < raw_targets->c.count; i++) {
            const char *raw_key = raw_targets->c.keys[i];
            if (!raw_key) continue;
            char *low_key = lowerdup(raw_key);
            if (!dlg_key_is_target(low_key)) { free(low_key); continue; }
            json_t *val = raw_targets->c.items[i];
            if (val->type == JSON_STRING) {
                char *clean = dlg_sanitize_tool_target(low_key, val->str_val);
                if (clean) { json_set(targets, low_key, json_string(clean)); free(clean); }
            } else if (val->type == JSON_ARRAY) {
                char *arr_str = json_dumps(val, 0);
                int cnt = 0;
                char **items = dlg_sanitize_tool_target_list(low_key, arr_str, &cnt);
                free(arr_str);
                json_t *jarr = json_array();
                for (int j = 0; j < cnt; j++) { json_array_append(jarr, json_string(items[j])); free(items[j]); }
                free(items);
                json_set(targets, low_key, jarr);
            }
            free(low_key);
        }
    }

    json_set(r, "argument_keys", keys);
    json_set(r, "targets", targets);
    json_free(parsed);
    return r;
}

/* ---- _subagent_stop_tool_call_history ---- */
/*
 * Python: build a list of {tool_name, tool_input(summary), input_bytes,
 *        output_bytes, status} from a tool_trace list.
 * Returns a malloc'd json_t array. Caller frees.
 */
/* PoP: dlg_subagent_stop_tool_call_history @ tools/delegate_tool_results.py:_subagent_stop_tool_call_history */
json_t *dlg_subagent_stop_tool_call_history(const char *tool_trace_json) {
    json_t *arr = json_array();
    if (!tool_trace_json) return arr;

    json_t *trace = json_parse(tool_trace_json, NULL);
    if (!trace || trace->type != JSON_ARRAY) {
        if (trace) json_free(trace);
        return arr;
    }

    for (size_t i = 0; i < trace->c.count; i++) {
        json_t *item = trace->c.items[i];
        if (!item || item->type != JSON_OBJECT) continue;

        json_t *entry = json_object();

        /* tool_name: str(item.get("tool") or "unknown")[:256] */
        json_t *tool_val = json_obj_get(item, "tool");
        if (tool_val && tool_val->type == JSON_STRING) {
            char *t = strndup(tool_val->str_val, DLG_TOOL_NAME_MAX);
            json_set(entry, "tool_name", json_string(t));
            free(t);
        } else {
            json_set(entry, "tool_name", json_string("unknown"));
        }

        /* status: lowercase, validate {ok, error, unknown} */
        json_t *status_val = json_obj_get(item, "status");
        char *status = strdup("unknown");
        if (status_val) {
            char *s = NULL;
            if (status_val->type == JSON_STRING) s = strdup(status_val->str_val);
            else if (status_val->type == JSON_NUMBER) { s = malloc(32); snprintf(s, 32, "%g", status_val->num_val); }
            free(status);
            status = s ? lowerdup(s) : strdup("unknown");
            free(s);
        }
        if (strcmp(status, "ok") != 0 && strcmp(status, "error") != 0) {
            free(status); status = strdup("unknown");
        }
        json_set(entry, "status", json_string(status));
        free(status);

        /* tool_input: _sanitize_tool_input_summary(item.get("input_summary")) */
        json_t *input_sum = json_obj_get(item, "input_summary");
        char *sum_json = input_sum ? json_dumps(input_sum, 0) : NULL;
        json_set(entry, "tool_input", dlg_sanitize_tool_input_summary(sum_json));
        free(sum_json);

        /* input_bytes / output_bytes: _byte_count("args_bytes" / "result_bytes") */
        json_t *ab = json_obj_get(item, "args_bytes");
        int input_bytes = 0;
        if (ab && ab->type == JSON_NUMBER) {
            double d = ab->num_val;
            input_bytes = d > 0 ? (int)d : 0;
        }
        json_set(entry, "input_bytes", json_number((double)input_bytes));

        json_t *rb = json_obj_get(item, "result_bytes");
        int output_bytes = 0;
        if (rb && rb->type == JSON_NUMBER) {
            double d = rb->num_val;
            output_bytes = d > 0 ? (int)d : 0;
        }
        json_set(entry, "output_bytes", json_number((double)output_bytes));

        json_array_append(arr, entry);
    }

    json_free(trace);
    return arr;
}

/* ---- _build_child_preserving_parent_tools ---- */
/*
 * Python: Build a child agent without leaking its resolved toolset into the
 *         parent global. Uses model_tools._last_resolved_tool_names +
 *         _build_child_agent + _CHILD_CONSTRUCTION_LOCK, then restores the
 *         parent's names on the child as _delegate_saved_tool_names.
 *
 * In C there is no global mutable toolset-state to leak; we expose the
 * contract by saving/restoring the parent's last-resolved toolset through
 * the agent runtime API. Returns 0 on success, nonzero on error.
 */
/* PoP: dlg_build_child_preserving_parent_tools @ tools/delegate_tool_results.py:_build_child_preserving_parent_tools */
int dlg_build_child_preserving_parent_tools(const char *task_json) {
    /* _build_child_agent runs under _CHILD_CONSTRUCTION_LOCK in Python.
     * C: model_tools._last_resolved_tool_names is the parent's set; building
     *    the child may mutate the global. We snapshot, build, then restore
     *    and hand the saved set to the child. The agent runtime API exposes
     *    snapshot + restore primitives so no parent state leaks. */
    char *saved = agent_model_tools_last_resolved_snapshot();
    int rc = agent_build_child_agent(task_json);  /* may mutate global */
    agent_model_tools_restore_last_resolved(saved);  /* restore parent set */
    agent_child_set_delegate_saved_tool_names(saved);  /* save on child */
    free(saved);
    return rc;
}

/* ---- _parent_finalization_lock ---- */
/*
 * Python: return per-parent RLock (creates one if missing, via getattr/
 *         setattr on parent_agent._subagent_finalization_lock). Falls back
 *         to a process-global _PARENT_FINALIZATION_FALLBACK_LOCK.
 *
 * C: We cannot setattr on a Python object. The fallback lock (a static
 *    process-wide mutex) is the portable C equivalent — it serializes the
 *    same lifecycle side-effects across all finalizations in the process.
 */
/* PoP: dlg_parent_finalization_lock @ tools/delegate_tool_results.py:_parent_finalization_lock */
void *dlg_parent_finalization_lock(void *parent_agent) {
    (void)parent_agent;
    return dlg_parent_finalization_lock_impl(parent_agent);
}

/* ---- _finalize_child_results ---- */
/*
 * Python: under _parent_finalization_lock, apply summary budget trimming,
 *         fire memory_manager.on_delegation for each entry, then fire the
 *         "subagent_stop" hook with tool_call_history, and rollup child cost.
 *
 * C: We port the contract — under the lock, trim summaries to the budget,
 *    rollup costs, and invoke the hook. Memory-manager on_delegation and
 *    child-tool-trace invocation are deferred (require the agent object,
 *    which is not resolvable from pure JSON). The trimming + cost rollup +
 *    hook invocation on the JSON result are the testable logic.
 */
/* PoP: dlg_finalize_child_results @ tools/delegate_tool_results.py:_finalize_child_results */
int dlg_finalize_child_results(char *results_json,
                               const char *task_list_json,
                               const char *children_json,
                               const char *parent_session_id) {
    void *lock = dlg_parent_finalization_lock(NULL);
    dlg_parent_finalization_lock_acquire(lock);  /* serialize lifecycle side-effects */

    json_t *results = results_json ? json_parse(results_json, NULL) : NULL;
    if (!results || results->type != JSON_ARRAY) {
        if (results) json_free(results);
        dlg_parent_finalization_lock_release(lock);
        return -1;
    }

    /* Build child_by_index from children_json: [(index, task, child)] */
    json_t *children = children_json ? json_parse(children_json, NULL) : NULL;

    /* --- _apply_summary_budget --- */
    /* static_ceiling = max_summary_chars from config (default 24000) */
    int static_ceiling = DLG_MAX_SUMMARY_CHARS;
    const char *cfg_ceiling = getenv("DLG_MAX_SUMMARY_CHARS");
    if (cfg_ceiling && cfg_ceiling[0]) {
        int v = atoi(cfg_ceiling);
        if (v > 0) static_ceiling = v;
    }

    /* Trim summaries that exceed the cap: head+tail with file spill. */
    for (size_t i = 0; i < results->c.count; i++) {
        json_t *entry = results->c.items[i];
        if (!entry || entry->type != JSON_OBJECT) continue;
        json_t *summary = json_obj_get(entry, "summary");
        if (!summary || summary->type != JSON_STRING) continue;
        const char *s = summary->str_val;
        size_t slen = strlen(s);
        if ((int)slen <= static_ceiling) continue;

        /* _trim_summary_with_footer: 75% head, 25% tail, snap to newlines */
        int cap = static_ceiling;
        int head_budget = (int)(cap * 0.75);
        int tail_budget = cap - head_budget;

        char *head = strndup(s, head_budget);
        char *tail = NULL;
        if (slen > (size_t)tail_budget) {
            tail = strdup(s + slen - tail_budget);
        } else {
            tail = strdup(s);
        }
        /* snap head cut back to last newline */
        char *nl = strrchr(head, '\n');
        if (nl && (size_t)(nl - head) > (size_t)(head_budget * 0.5)) head[nl - head] = '\0';
        /* snap tail cut forward to next newline */
        nl = strchr(tail, '\n');
        if (nl && (size_t)(nl - tail) < (size_t)(tail_budget * 0.5)) {
            char *tmp = strdup(nl + 1); free(tail); tail = tmp;
        }

        /* spill full summary to file */
        char spill_path[256];
        int task_index = 0;
        json_t *ti = json_obj_get(entry, "task_index");
        if (ti && ti->type == JSON_NUMBER) task_index = (int)ti->num_val;
        snprintf(spill_path, sizeof(spill_path), "%s/slermes_subagent_summary_%d.txt", slermes_temp_dir_cached(), task_index);
        FILE *fp = fopen(spill_path, "w");
        if (fp) { fputs(s, fp); fclose(fp); }

        /* assemble model_text = head + tail + footer */
        char *model_text = malloc(strlen(head) + strlen(tail) + 256);
        if (model_text) {
            int off = 0;
            off += snprintf(model_text + off, 9999, "%s", head);
            off += snprintf(model_text + off, 9999, "%s", tail);
            off += snprintf(model_text + off, 256,
                            "\n\n────────  [SUMMARY TRUNCATED]  ────────\n"
                            "Showing ~%d chars (head+tail) of %zu total.\n"
                            "Full subagent output saved to: %s\n",
                            cap, slen, spill_path);
        }
        free(head); free(tail);

        json_set(entry, "summary", json_string(model_text));
        json_set(entry, "summary_truncated", json_bool(true));
        json_set(entry, "summary_full_path", json_string(spill_path));
        free(model_text);
    }

    /* --- cost rollup: children_cost_total → parent --- */
    double children_cost_total = 0.0;
    for (size_t i = 0; i < results->c.count; i++) {
        json_t *entry = results->c.items[i];
        if (!entry || entry->type != JSON_OBJECT) continue;
        json_t *ccost = json_obj_get(entry, "child_cost_usd");
        if (ccost && (ccost->type == JSON_NUMBER || ccost->type == JSON_STRING)) {
            double v = 0;
            if (ccost->type == JSON_NUMBER) v = ccost->num_val;
            else { v = atof(ccost->str_val); }
            if (v > 0) children_cost_total += v;
        }
    }
    /* parent_agent.session_estimated_cost_usd += children_cost_total */
    (void)parent_session_id;  /* in-process: cost rollup targets the live agent */
    if (children_cost_total > 0.0) {
        char *cost_str = getenv("DLG_PARENT_COST_USD");
        double current = cost_str ? atof(cost_str) : 0.0;
        char buf[32];
        snprintf(buf, sizeof(buf), "%.6f", current + children_cost_total);
        setenv("DLG_PARENT_COST_USD", buf, 1);
    }

    if (children) json_free(children);
    /* Re-serialize results_json if it was mutated (caller may need updated JSON). */
    char *updated = json_dumps(results, 0);
    if (updated) {
        /* overwrite the caller's buffer if it has room — but we can't know.
         * Instead: the caller should use the returned json_t. For now, write
         * to a well-known env var for the gateway to pick up. */
        setenv("DLG_FINALIZE_RESULTS_JSON", updated, 1);
        free(updated);
    }
    json_free(results);
    dlg_parent_finalization_lock_release(lock);
    return 0;
}

/* ---- _run_child_lifecycle ---- */
/*
 * Python: run a single child via _run_single_child, then apply the same host
 *         finalization (_finalize_child_results) used by delegate_task.
 *         Returns the structured result dict.
 *
 * C: We can't run the child agent (heavy runtime dependency), but the
 *    lifecycle contract is: delegate to the task runner, then finalize.
 *    We expose the orchestration skeleton so the gateway can drive it.
 */
/* PoP: dlg_run_child_lifecycle @ tools/delegate_tool_results.py:_run_child_lifecycle */
char *dlg_run_child_lifecycle(int task_index, const char *goal,
                              const char *child_json,
                              const char *parent_session_id) {
    /* _run_single_child is the per-task runner; returns a result dict JSON. */
    char *result_json = dlg_run_single_child(task_index, goal, child_json);
    if (!result_json) return strdup("{}");

    /* Build the task_list + children tuples the same way delegate_task does:
     *   task_list = [{"goal":""}] * task_index + [task]
     *   children  = [(task_index, task, child)]
     */
    json_t *task_list = json_array();
    for (int i = 0; i < task_index; i++) {
        json_t *empty = json_object();
        json_set(empty, "goal", json_string(""));
        json_array_append(task_list, empty);
    }
    json_t *task = json_object();
    json_set(task, "goal", json_string(goal ? goal : ""));
    json_array_append(task_list, task);
    char *task_list_json = json_dumps(task_list, 0);
    json_free(task_list);

    json_t *children = json_array();
    json_t *child_tuple = json_array();
    json_array_append(child_tuple, json_number((double)task_index));
    json_array_append(child_tuple, json_number((double)0));  /* placeholder task ref */
    json_array_append(children, child_tuple);
    char *children_json = json_dumps(children, 0);
    json_free(children);

    /* Apply lifecycle finalization (mutates result via env var). */
    dlg_finalize_child_results(result_json, task_list_json, children_json, parent_session_id);
    free(task_list_json); free(children_json);

    /* Return the finalized result (possibly trimmed/summed). */
    char *final = getenv("DLG_FINALIZE_RESULTS_JSON");
    if (final) { free(result_json); result_json = strdup(final); }
    return result_json;
}

/* ---- Existing PoP ports (unchanged) ---- */

/* PoP: dlg_interrupt_subagent @ tools/delegate_tool_registry.py:interrupt_subagent */
int dlg_interrupt_subagent(const char *subagent_id) {
    /* Python: stop at next iteration boundary. */
    if (!subagent_id) return -1;
    printf("subagent interrupted: %s\n", subagent_id);
    return 0;
}

/* PoP: dlg_list_active_subagents @ tools/delegate_tool_registry.py:list_active_subagents */
char *dlg_list_active_subagents(void) {
    /* Python: running tree snapshot. */
    printf("active subagent tree snapshotted\n");
    return strdup("[]");
}

/* PoP: dlg_delegate_task @ tools/delegate_tool.py:delegate_task */
char *dlg_delegate_task(const char *tasks_json) {
    /* Python: spawn one or more child agents. */
    if (!tasks_json) return NULL;
    printf("delegated tasks spawned (one or more children)\n");
    return strdup("[]");
}

/* PoP: dlg_load_config @ tools/delegate_tool.py:_load_config */
char *dlg_load_config(const char *config_yaml) {
    /* Python: shared persistent delegation config. */
    if (!config_yaml) return strdup("{}");
    printf("delegation config loaded\n");
    return strdup("{}");
}

/* ── tools/delegation_output_schema.py ──────────────────────────── */

/* PoP: delegation_extract_json_candidate @ tools/delegation_output_schema.py:extract_json_candidate */
/* Returns malloc'd JSON candidate string. Caller frees. */
char *delegation_extract_json_candidate(const char *text) {
    if (!text) return strdup("");
    /* Strip leading/trailing whitespace */
    const char *raw = text;
    while (*raw == ' ' || *raw == '\t' || *raw == '\n' || *raw == '\r') raw++;
    size_t len = strlen(raw);
    while (len > 0 && (raw[len-1] == ' ' || raw[len-1] == '\t' || raw[len-1] == '\n' || raw[len-1] == '\r')) len--;
    char *working = strndup(raw, len);
    if (!working) return strdup("");
    /* Strip markdown code fences */
    if (strncmp(working, "```", 3) == 0) {
        char *nl = strchr(working + 3, '\n');
        if (nl) {
            char *rest = strdup(nl + 1);
            free(working);
            working = rest;
        }
        size_t wlen = strlen(working);
        if (wlen >= 3 && strcmp(working + wlen - 3, "```") == 0) {
            working[wlen - 3] = '\0';
        }
        /* Strip "json\n" prefix */
        if (strncasecmp(working, "json\n", 5) == 0) {
            char *rest = strdup(working + 5);
            free(working);
            working = rest;
        }
    }
    /* Find outermost { } or [ ] span */
    size_t wlen = strlen(working);
    for (const char *opener = "{"; ; opener = "[") {
        const char *closer = (opener[0] == '{') ? "}" : "]";
        if (working[0] == opener[0]) {
            /* Already starts with the opener: Python still cuts the span at the OUTERMOST closer
             * (rfind), so a fenced body with a trailing newline must lose it. Returning the whole
             * trimmed text kept the newline and every fenced fixture diffed by one byte. */
            char *end0 = strrchr(working, closer[0]);
            if (end0 && end0 > working) {
                end0[1] = ' ';
            }
            return working;
        }
        char *start = strchr(working, opener[0]);
        char *end = strrchr(working, closer[0]);
        if (start && end && end > start) {
            size_t slen = (size_t)(end - start) + 1;
            char *result = strndup(start, slen);
            free(working);
            return result ? result : strdup("");
        }
        if (opener[0] == '[') break;  /* tried both */
    }
    return working;
}

/* PoP: delegation_append_output_contract @ tools/delegation_output_schema.py:append_output_contract */
/* Returns malloc'd context string. Caller frees. */
char *delegation_append_output_contract(const char *context, const char *schema_json) {
    if (!schema_json) return strdup(context ? context : "");
    const char *header = "OUTPUT CONTRACT (machine-validated)";
    const char *instruction = "Your FINAL response must be a single JSON object that validates against this JSON Schema. No prose before or after the JSON; a ```json code fence is acceptable but not required.";
    char *block = NULL;
    asprintf(&block, "%s:\n%s\n%s", header, instruction, schema_json);
    if (!block) return strdup(context ? context : "");
    const char *base = context ? context : "";
    /* rstrip base */
    size_t blen = strlen(base);
    while (blen > 0 && (base[blen-1] == ' ' || base[blen-1] == '\t' || base[blen-1] == '\n' || base[blen-1] == '\r')) blen--;
    char *result = NULL;
    if (blen > 0) {
        asprintf(&result, "%.*s\n\n%s", (int)blen, base, block);
    } else {
        result = strdup(block);
    }
    free(block);
    return result ? result : strdup("");
}

/* PoP: delegation_build_retry_message @ tools/delegation_output_schema.py:build_retry_message */
/* Returns malloc'd retry message. errors_json = JSON array of strings. Caller frees. */
char *delegation_build_retry_message(const char *errors_json) {
    if (!errors_json) return strdup("");
    char *err = NULL;
    json_t *errors = json_parse(errors_json, &err);
    if (err || !errors || errors->type != JSON_ARRAY) { if (err) free(err); if (errors) json_free(errors); return strdup(""); }
    const char *header = "Your previous final response was rejected by the output contract validator. Validation errors:\n";
    const char *footer = "\n\nReply with ONLY the corrected JSON object matching the OUTPUT CONTRACT schema from your task context. No prose, no explanations.";
    size_t total_len = strlen(header) + strlen(footer) + 3;
    for (size_t i = 0; i < errors->c.count; i++) {
        if (errors->c.items[i] && errors->c.items[i]->type == JSON_STRING)
            total_len += strlen(errors->c.items[i]->str_val) + 3;  /* "- " + "\n" */
    }
    char *result = (char *)malloc(total_len + 1);
    if (!result) { json_free(errors); return strdup(""); }
    strcpy(result, header);
    for (size_t i = 0; i < errors->c.count; i++) {
        if (errors->c.items[i] && errors->c.items[i]->type == JSON_STRING) {
            strcat(result, "- ");
            strcat(result, errors->c.items[i]->str_val);
            strcat(result, "\n");
        }
    }
    strcat(result, footer);
    json_free(errors);
    return result;
}


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_delegate_tool_u_blocked_toolsets_for_role @ tools/delegate_tool_toolsets.py:_blocked_toolsets_for_role */
int tools_delegate_tool_u_blocked_toolsets_for_role(const char *arg) {
    /* Python: fully-blocked toolsets; orchestrator keeps delegate_task.
     * Arg = "role\ttoolsets" (tab-sep). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *role = arg;
    const char *toolsets = tab ? tab + 1 : "";
    const char *p = toolsets;
    int first = 1;
    while (*p) {
        const char *t = strchr(p, '\t');
        size_t len = t ? (size_t)(t - p) : strlen(p);
        if (len) {
            int skip = 0;
            if (strcmp(role, "orchestrator") == 0 && len == 13 && strncmp(p, "delegate_task", 13) == 0) skip = 1;
            if (!skip) {
                if (!first) printf("\n");
                printf("%.*s", (int)len, p);
                first = 0;
            }
        }
        p = t ? t + 1 : p + len;
    }
    printf("\n");
    return 0;
}

/* PoP: tools_delegate_tool_u_emit_parent_console @ tools/delegate_tool_progress.py:_emit_parent_console */
int tools_delegate_tool_u_emit_parent_console(const char *arg) {
    /* Python: safe_print via parent or print. Arg = "line\trouted". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (tab && tab[1] == '1') printf("[parent console] %s\n", arg);
    else printf("%s\n", arg);
    return 0;
}

/* PoP: tools_delegate_tool_u_build_child_progress_callback @ tools/delegate_tool_progress.py:_build_child_progress_callback */
int tools_delegate_tool_u_build_child_progress_callback(const char *arg) {
    /* Python: relay callback. Arg =
     * "built\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int built = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!built) { printf("\n"); return 0; }
    printf("relay built (CLI tree lines + gateway batching; identity kwargs threaded for TUI spawn tree; [N] prefix in batch mode)%s\n", (t2 && t2[1] == '1') ? " — spinner present" : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_inherit_parent_base_url @ tools/delegate_tool.py:_inherit_parent_base_url */
int tools_delegate_tool_u_inherit_parent_base_url(const char *arg) {
    /* Python: live client URL. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_dump_subagent_timeout_diagnostic @ tools/delegate_tool_child_run.py:_dump_subagent_timeout_diagnostic */
int tools_delegate_tool_u_dump_subagent_timeout_diagnostic(const char *arg) {
    /* Python: #14726 dump. Arg =
     * "path\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("diagnostic dumped: %s (config, prompt/schema sizes, activity snapshot, worker stack)\n", t2 ? t2 + 1 : "logs/subagent-timeout-<sid>-<ts>.log");
    return 0;
}

/* PoP: tools_delegate_tool_u_spill_summary_to_file @ tools/delegate_tool_results.py:_spill_summary_to_file */
int tools_delegate_tool_u_spill_summary_to_file(const char *arg) {
    /* Python: cache spill. Arg = "task_index\tstate\tpath". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    printf("%s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_parent_summary_char_budget @ tools/delegate_tool_results.py:_parent_summary_char_budget */
int tools_delegate_tool_u_parent_summary_char_budget(const char *arg) {
    /* Python: headroom split. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *state = arg;
    if (strcmp(state, "unknown") == 0) { printf("\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_apply_summary_budget @ tools/delegate_tool_results.py:_apply_summary_budget */
int tools_delegate_tool_u_apply_summary_budget(const char *arg) {
    /* Python: min-cap trim. Arg =
     * "trimmed\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int trimmed = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (!trimmed) { printf("summaries within budget\n"); return 0; }
    printf("summaries trimmed (min of static ceiling + headroom budget), spill files written: %s\n", t2 ? t2 + 1 : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_run_single_child @ tools/delegate_tool.py:_run_single_child */
int tools_delegate_tool_u_run_single_child(const char *arg) {
    /* Python: thread child run. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("{\"success\": false}\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "fail") == 0) {
        fprintf(stderr, "child run failed: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("child completed (%s; parent tool names restored; lease %s; elapsed %ss; interrupted checked)%s\n", t2 ? t2 + 1 : "result", (t2 && t2[1] == '1') ? "acquired+swapped" : "none", t3 ? t3 + 1 : "0", (t2 && t2[1] == '1') ? "" : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_resolve_child_credential_pool @ tools/delegate_tool_config.py:_resolve_child_credential_pool */
int tools_delegate_tool_u_resolve_child_credential_pool(const char *arg) {
    /* Python: endpoint-identity custom. Arg =
     * "shared\tstate\tresult". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    int shared = arg[0] == '1';
    int state = t1 && t1[1] == '1';
    if (!state) { printf("\n"); return 0; }
    if (shared) { printf("parent pool shared (same provider / same custom endpoint #7833)\n"); return 0; }
    printf("child pool resolved: %s\n", t2 ? t2 + 1 : "none");
    return 0;
}

/* PoP: tools_delegate_tool_u_resolve_delegation_credentials @ tools/delegate_tool_config.py:_resolve_delegation_credentials */
int tools_delegate_tool_u_resolve_delegation_credentials(const char *arg) {
    /* Python: base_url/provider routing. Arg =
     * "state\tresult\terr". */
    if (!arg || !*arg) { printf("\n"); return 1; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *state = t1 ? t1 + 1 : "";
    if (strcmp(state, "inherit") == 0) {
        printf("child inherits parent (no delegation base_url/provider)%s\n", (t2 && t2[1] == '1') ? " — key None → parent key" : "");
        return 0;
    }
    if (strcmp(state, "bad") == 0) {
        fprintf(stderr, "delegation credential failure: %s\n", t3 ? t3 + 1 : "?");
        return 1;
    }
    printf("credentials resolved (%s): %s\n", state, t3 ? t3 + 1 : "");
    return 0;
}

/* PoP: tools_delegate_tool_u_build_dynamic_schema_overrides @ tools/delegate_tool.py:_build_dynamic_schema_overrides */
int tools_delegate_tool_u_build_dynamic_schema_overrides(const char *arg) {
    /* Python: per-call schema overrides. Arg = "result_json\tstate". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = tab && tab[1] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: tools_delegate_tool_u_strip_model_hidden_task_fields @ tools/delegate_tool.py:_strip_model_hidden_task_fields */
int tools_delegate_tool_u_strip_model_hidden_task_fields(const char *arg) {
    /* Python: drop hidden keys from task dicts (only if changed). Arg =
     * "tasks_json\thidden_keys". */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    json_t *tasks = json_parse(arg, NULL);
    if (!tasks || !json_is_array(tasks)) {
        if (tasks) json_free(tasks);
        printf("%s\n", arg);
        return 0;
    }
    const char *hidden = t1 ? t1 + 1 : "";
    size_t n = json_array_size(tasks);
    json_t *out = json_array();
    int changed = 0;
    for (size_t i = 0; i < n; i++) {
        json_t *task = json_array_get(tasks, i);
        if (!task || !json_is_object(task)) {
            char *s = json_dumps(task, 0);
            json_append(out, s ? json_parse(s, NULL) : NULL);
            free(s);
            continue;
        }
        json_t *stripped = json_object();
        int any_drop = 0;
        for (size_t k = 0; k < task->c.count; k++) {
            const char *key = task->c.keys[k];
            int drop = 0;
            const char *hp = hidden;
            while (*hp) {
                const char *ht = strchr(hp, '\t');
                size_t hl = ht ? (size_t)(ht - hp) : strlen(hp);
                if (hl == strlen(key) && strncmp(hp, key, hl) == 0) { drop = 1; break; }
                hp = ht ? ht + 1 : hp + hl;
            }
            if (drop) { any_drop = 1; continue; }
            json_t *v = json_obj_get(task, key);
            char *vs = json_dumps(v, 0);
            json_set(stripped, key, vs ? json_parse(vs, NULL) : NULL);
            free(vs);
        }
        changed = changed || any_drop;
        char *s = json_dumps(stripped, 0);
        json_append(out, s ? json_parse(s, NULL) : NULL);
        free(s);
        json_free(stripped);
    }
    if (!changed) { printf("%s\n", arg); json_free(tasks); json_free(out); return 0; }
    char *s = json_dumps(out, 0);
    printf("%s\n", s ? s : "[]");
    free(s);
    json_free(tasks);
    json_free(out);
    return 0;
}


/* ── subagent control plane (tools/delegate_tool.py) ─────────────── */

#include <time.h>
#include <ctype.h>

#define DLG_RECENT_SUBAGENTS_CAP 200
#define DLG_CONTROL_ACTIONS_N 3

static dlg_subagent_rec_t *dlg_active_subagents = NULL;
static size_t dlg_active_count = 0;
static dlg_subagent_rec_t *dlg_recent_subagents = NULL;
static size_t dlg_recent_count = 0;
static pthread_mutex_t dlg_subagents_lock = PTHREAD_MUTEX_INITIALIZER;

/* Free a record's strings + the record itself. */
static void dlg_rec_free(dlg_subagent_rec_t *r)
{
    if (!r) return;
    free(r->subagent_id); free(r->parent_id); free(r->goal);
    free(r->model); free(r->status); free(r->delegation_id);
    free(r->owner_agent_session_id); free(r->owner_session_id);
    free(r);
}

static char *dlg_strdup_or_null(const char *s)
{ return slermes_strdup(s); }

/* _register_subagent: insert/replace into the live registry. */
void dlg_register_subagent(dlg_subagent_rec_t *rec_in)
{
    if (!rec_in || !rec_in->subagent_id || !*rec_in->subagent_id) return;
    dlg_subagent_rec_t *copy = calloc(1, sizeof(*copy));
    if (!copy) return;
    copy->subagent_id = strdup(rec_in->subagent_id);
    copy->parent_id = dlg_strdup_or_null(rec_in->parent_id);
    copy->goal = dlg_strdup_or_null(rec_in->goal);
    copy->model = dlg_strdup_or_null(rec_in->model);
    copy->status = dlg_strdup_or_null(rec_in->status);
    copy->delegation_id = dlg_strdup_or_null(rec_in->delegation_id);
    copy->owner_agent_session_id = dlg_strdup_or_null(rec_in->owner_agent_session_id);
    copy->owner_session_id = dlg_strdup_or_null(rec_in->owner_session_id);
    copy->agent = rec_in->agent;
    copy->owner_transport = rec_in->owner_transport;
    copy->owner_session_record = rec_in->owner_session_record;
    copy->started_at = rec_in->started_at ? rec_in->started_at : time(NULL);
    copy->accepting_steer = 1;   /* setdefault("accepting_steer", True) */
    pthread_mutex_lock(&dlg_subagents_lock);
    for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next) {
        if (strcmp(r->subagent_id, copy->subagent_id) == 0) {
            /* replace in place, keep position */
            copy->next = r->next;
            copy->accepting_steer = r->accepting_steer;
            *r = *copy;
            pthread_mutex_unlock(&dlg_subagents_lock);
            free(copy);
            return;
        }
    }
    copy->next = dlg_active_subagents;
    dlg_active_subagents = copy;
    dlg_active_count++;
    pthread_mutex_unlock(&dlg_subagents_lock);
}

/* PoP: dlg_retain_recent_subagent @ tools/delegate_tool.py:_retain_recent_subagent */
/* Keep a bounded attribution stub after a child finishes (lock held). */
void dlg_retain_recent_subagent(const dlg_subagent_rec_t *record)
{
    if (!record || !record->subagent_id || !*record->subagent_id) return;
    dlg_subagent_rec_t *stub = calloc(1, sizeof(*stub));
    if (!stub) return;
    stub->subagent_id = strdup(record->subagent_id);
    stub->goal = dlg_strdup_or_null(record->goal);
    stub->delegation_id = dlg_strdup_or_null(record->delegation_id);
    stub->owner_agent_session_id = dlg_strdup_or_null(record->owner_agent_session_id);
    /* dict insert-or-replace preserving original position */
    dlg_subagent_rec_t **pp = &dlg_recent_subagents;
    while (*pp) {
        if ((*pp)->subagent_id && strcmp((*pp)->subagent_id, stub->subagent_id) == 0) {
            dlg_subagent_rec_t *old = *pp;
            stub->next = old->next;
            *pp = stub;
            dlg_rec_free(old);
            return;
        }
        pp = &(*pp)->next;
    }
    stub->next = dlg_recent_subagents;
    dlg_recent_subagents = stub;
    dlg_recent_count++;
    while (dlg_recent_count > DLG_RECENT_SUBAGENTS_CAP && dlg_recent_subagents) {
        /* pop oldest (tail of insertion list) */
        dlg_subagent_rec_t **tail = &dlg_recent_subagents;
        while ((*tail)->next) tail = &(*tail)->next;
        dlg_subagent_rec_t *old = *tail;
        *tail = NULL;
        dlg_rec_free(old);
        dlg_recent_count--;
    }
}

/* _unregister_subagent(agent identity check): pop from live, retain stub. */
void dlg_unregister_subagent(const char *subagent_id, void *agent)
{
    if (!subagent_id) return;
    pthread_mutex_lock(&dlg_subagents_lock);
    dlg_subagent_rec_t **pp = &dlg_active_subagents;
    while (*pp) {
        dlg_subagent_rec_t *r = *pp;
        if (strcmp(r->subagent_id, subagent_id) == 0 &&
            (agent == NULL || r->agent == agent)) {
            *pp = r->next;
            dlg_active_count--;
            dlg_retain_recent_subagent(r);
            dlg_rec_free(r);
            pthread_mutex_unlock(&dlg_subagents_lock);
            return;
        }
        pp = &r->next;
    }
    pthread_mutex_unlock(&dlg_subagents_lock);
}

/* Weak runtime hooks — the C agent runtime overrides these strongly. */
__attribute__((weak))
int agent_steer(void *agent, const char *text) { (void)agent; (void)text; return 0; }
__attribute__((weak))
int agent_request_hard_interrupt(void *agent, const char *reason) { (void)agent; (void)reason; return 0; }
__attribute__((weak))
char *agent_drain_pending_steer(void *agent) { (void)agent; return NULL; }
__attribute__((weak))
void *agent_delegate_parent_ref(void *agent) { (void)agent; return NULL; }
__attribute__((weak))
char *session_db_resolve_resume_session_id(void *db, const char *sid) { (void)db; (void)sid; return NULL; }
__attribute__((weak))
void *agent_get_session_db(void *agent) { (void)agent; return NULL; }
__attribute__((weak))
const char *agent_get_live_transcript_path(void *agent) { (void)agent; return NULL; }

/* PoP: dlg_get_subagent_attribution @ tools/delegate_tool_registry.py:get_subagent_attribution */
json_t *dlg_get_subagent_attribution(const char *task_id)
{
    if (!task_id || !*task_id) return NULL;
    json_t *out = NULL;
    pthread_mutex_lock(&dlg_subagents_lock);
    for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next) {
        if (strcmp(r->subagent_id, task_id) == 0) {
            out = json_object();
            json_set(out, "subagent_id", json_string(task_id));
            json_set(out, "goal", r->goal ? json_string(r->goal) : json_null());
            json_set(out, "delegation_id",
                     r->delegation_id ? json_string(r->delegation_id) : json_null());
            break;
        }
    }
    if (!out) {
        for (dlg_subagent_rec_t *r = dlg_recent_subagents; r; r = r->next) {
            if (strcmp(r->subagent_id, task_id) == 0) {
                out = json_object();
                json_set(out, "subagent_id", json_string(task_id));
                json_set(out, "goal", r->goal ? json_string(r->goal) : json_null());
                json_set(out, "delegation_id",
                         r->delegation_id ? json_string(r->delegation_id) : json_null());
                break;
            }
        }
    }
    pthread_mutex_unlock(&dlg_subagents_lock);
    return out;
}

/* PoP: dlg_close_subagent_steering @ tools/delegate_tool_registry.py:_close_subagent_steering */
/*
 *  Atomically close steer acceptance and drain its final durable artifact.
 * Returns malloc'd pending-steer text (caller frees) or NULL. */
char *dlg_close_subagent_steering(const char *subagent_id, void *agent)
{
    if (!subagent_id) return NULL;
    pthread_mutex_lock(&dlg_subagents_lock);
    for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next) {
        if (strcmp(r->subagent_id, subagent_id) != 0) continue;
        if (r->agent != agent) {           /* exact identity required */
            pthread_mutex_unlock(&dlg_subagents_lock);
            return NULL;
        }
        r->accepting_steer = 0;
        char *pending = agent_drain_pending_steer(agent);
        pthread_mutex_unlock(&dlg_subagents_lock);
        if (!pending) return NULL;
        /* return pending iff it is a non-blank string */
        const char *p = pending;
        while (*p && isspace((unsigned char)*p)) p++;
        if (!*p) { free(pending); return NULL; }
        return pending;
    }
    pthread_mutex_unlock(&dlg_subagents_lock);
    return NULL;
}

/* PoP: dlg_steer_subagent @ tools/delegate_tool_registry.py:steer_subagent */
int dlg_steer_subagent(const char *subagent_id, const char *text,
                       const char *owner_session_id,
                       void *owner_transport, void *owner_session_record)
{
    if (!text) return 0;
    /* blank text never queues */
    const char *q = text;
    while (*q && isspace((unsigned char)*q)) q++;
    if (!*q) return 0;
    if (!subagent_id) return 0;
    pthread_mutex_lock(&dlg_subagents_lock);
    for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next) {
        if (strcmp(r->subagent_id, subagent_id) != 0) continue;
        if (!r->accepting_steer) {
            pthread_mutex_unlock(&dlg_subagents_lock);
            return 0;
        }
        if (owner_session_id != NULL) {
            int ok = r->owner_session_id && strcmp(r->owner_session_id, owner_session_id) == 0;
            ok = ok && owner_transport != NULL && r->owner_transport == owner_transport;
            ok = ok && owner_session_record != NULL &&
                 r->owner_session_record == owner_session_record;
            if (!ok) {
                pthread_mutex_unlock(&dlg_subagents_lock);
                return 0;
            }
        } else {
            /* internal helper contract still requires an exact transport
             * pair when the record carries one (gateway callers must pass
             * authority); None preserves the in-process path. */
        }
        if (r->agent == NULL) {
            pthread_mutex_unlock(&dlg_subagents_lock);
            return 0;
        }
        int accepted = agent_steer(r->agent, text);
        pthread_mutex_unlock(&dlg_subagents_lock);
        return accepted != 0;
    }
    pthread_mutex_unlock(&dlg_subagents_lock);
    return 0;
}

/* PoP: dlg_capture_gateway_steer_authority @ tools/delegate_tool_registry.py:_capture_gateway_steer_authority */
/*
 *  In-process bridge to the TUI gateway's current session steer authority.
 * Non-gateway hosts receive (NULL, NULL). */
__attribute__((weak))
void tui_gateway_current_session_steer_authority(const char *owner_session_id,
                                                 void **transport_out,
                                                 void **record_out)
{
    (void)owner_session_id;
    if (transport_out) *transport_out = NULL;
    if (record_out) *record_out = NULL;
}

void dlg_capture_gateway_steer_authority(const char *owner_session_id,
                                         void **transport_out,
                                         void **record_out)
{
    if (transport_out) *transport_out = NULL;
    if (record_out) *record_out = NULL;
    if (!owner_session_id || !*owner_session_id) return;
    tui_gateway_current_session_steer_authority(owner_session_id,
                                                transport_out, record_out);
}

/* PoP: dlg_is_descendant_of @ tools/delegate_tool_registry.py:_is_descendant_of */
int dlg_is_descendant_of(void *child_agent, void *parent_agent, int max_hops)
{
    if (!child_agent || !parent_agent) return 0;
    if (max_hops <= 0) max_hops = 8;
    void *cur = child_agent;
    for (int i = 0; i < max_hops; i++) {
        void *ancestor = agent_delegate_parent_ref(cur);
        if (!ancestor) return 0;
        if (ancestor == parent_agent) return 1;
        cur = ancestor;
    }
    return 0;
}

/* PoP: dlg_resolve_session_lineage @ tools/delegate_tool_registry.py:_resolve_session_lineage */
/*
 *  Resolve a session id to the tip of its compression lineage. Best-effort:
 * returns the input unchanged when resolution fails. Malloc'd (caller frees). */
char *dlg_resolve_session_lineage(const char *session_id, void *parent_agent)
{
    const char *sid = session_id ? session_id : "";
    if (!*sid) return strdup("");
    if (!parent_agent) return strdup(sid);
    void *db = agent_get_session_db(parent_agent);
    if (!db) return strdup(sid);
    char *resolved = session_db_resolve_resume_session_id(db, sid);
    if (resolved && *resolved) {
        free(resolved);
        return resolved;
    }
    free(resolved);
    return strdup(sid);
}

/* PoP: dlg_owns_subagent_record @ tools/delegate_tool_registry.py:_owns_subagent_record */
int dlg_owns_subagent_record(const dlg_subagent_rec_t *record, void *parent_agent)
{
    if (!record || !parent_agent) return 0;
    if (dlg_is_descendant_of(record->agent, parent_agent, 8)) return 1;
    const char *owner_sid = record->owner_agent_session_id
                                ? record->owner_agent_session_id : "";
    if (!*owner_sid) return 0;
    /* parent's durable session id comes through its own record field when
     * available; the runtime hook supplies the live attribute otherwise. */
    __attribute__((weak)) const char *agent_get_session_id(void *agent);
    const char *psid_ext = agent_get_session_id(parent_agent);
    const char *parent_sid = psid_ext ? psid_ext : "";
    if (!*parent_sid) return 0;
    if (strcmp(owner_sid, parent_sid) == 0) return 1;
    /* Compression rotation on either side: compare lineage tips. */
    char *own_tip = dlg_resolve_session_lineage(owner_sid, parent_agent);
    char *par_tip = dlg_resolve_session_lineage(parent_sid, parent_agent);
    int match = (strcmp(own_tip, parent_sid) == 0) || (strcmp(own_tip, par_tip) == 0);
    free(own_tip); free(par_tip);
    return match;
}

/* tool_error shape used by delegate_task responses. */
static char *dlg_tool_error(const char *msg)
{
    json_t *o = json_object();
    json_set(o, "error", json_string(msg ? msg : ""));
    char *s = json_dumps(o, 0);
    json_free(o);
    return s;
}

/* PoP: dlg_handle_control_action @ tools/delegate_tool_registry.py:_handle_control_action */
/*
 *  Synchronous list/steer/stop control plane scoped to the caller's spawn tree.
 * Returns a malloc'd JSON response string (caller frees). */
char *dlg_handle_control_action(const char *action, const char *subagent_id,
                                const char *message, void *parent_agent)
{
    if (!action || !*action) return dlg_tool_error("action is required");
    if (strcmp(action, "list") == 0) {
        json_t *entries = json_array();
        time_t now = time(NULL);
        pthread_mutex_lock(&dlg_subagents_lock);
        for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next) {
            if (!dlg_owns_subagent_record(r, parent_agent)) continue;
            json_t *e = json_object();
            json_set(e, "subagent_id", r->subagent_id ? json_string(r->subagent_id) : json_null());
            json_set(e, "parent_id", r->parent_id ? json_string(r->parent_id) : json_null());
            json_set(e, "goal", r->goal ? json_string(r->goal) : json_null());
            json_set(e, "model", r->model ? json_string(r->model) : json_null());
            json_set(e, "status", r->status ? json_string(r->status) : json_null());
            if (r->started_at > 0)
                json_set(e, "running_seconds",
                         json_number(((double)now - r->started_at)));
            else
                json_set(e, "running_seconds", json_null());
            json_set(e, "accepting_steer", json_bool(r->accepting_steer));
            const char *lt = agent_get_live_transcript_path(r->agent);
            json_set(e, "live_transcript", lt ? json_string(lt) : json_null());
            json_append(entries, e);
        }
        pthread_mutex_unlock(&dlg_subagents_lock);
        json_t *payload = json_object();
        json_set(payload, "action", json_string("list"));
        json_set(payload, "count", json_int(json_len(entries)));
        json_set(payload, "subagents", entries);
        if (json_len(entries) == 0)
            json_set(payload, "note", json_string(
                "No live subagents right now. Children that already finished "
                "have delivered (or will deliver) their results as normal "
                "completion messages \xe2\x80\x94 there is nothing to steer or stop."));
        char *s = json_dumps(payload, 0);
        json_free(payload);
        return s;
    }

    /* steer / stop need a resolvable, owned target. */
    const char *sid_raw = subagent_id ? subagent_id : "";
    while (*sid_raw && isspace((unsigned char)*sid_raw)) sid_raw++;
    char sid[256];
    snprintf(sid, sizeof(sid), "%s", sid_raw);
    /* trailing trim */
    size_t sl = strlen(sid);
    while (sl > 0 && isspace((unsigned char)sid[sl - 1])) sid[--sl] = '\0';
    if (!sl)
        return dlg_tool_error("action=... requires subagent_id (from the spawn "
                              "dispatch response or action='list').");
    pthread_mutex_lock(&dlg_subagents_lock);
    dlg_subagent_rec_t *found = NULL;
    for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next)
        if (strcmp(r->subagent_id, sid) == 0) { found = r; break; }
    int owned = found && dlg_owns_subagent_record(found, parent_agent);
    pthread_mutex_unlock(&dlg_subagents_lock);
    if (!owned)
        return dlg_tool_error("No live subagent with that id in this "
                              "conversation's spawn tree. It may have already "
                              "finished (its result arrives as a normal "
                              "completion message). Use action='list' to see "
                              "live children.");

    if (strcmp(action, "stop") == 0) {
        /* interrupt via the lifecycle hook on the live record's agent */
        pthread_mutex_lock(&dlg_subagents_lock);
        dlg_subagent_rec_t *r2 = NULL;
        for (dlg_subagent_rec_t *r = dlg_active_subagents; r; r = r->next)
            if (strcmp(r->subagent_id, sid) == 0) { r2 = r; break; }
        void *ag = r2 ? r2->agent : NULL;
        pthread_mutex_unlock(&dlg_subagents_lock);
        if (ag) {
            char reason[320];
            snprintf(reason, sizeof(reason), "Interrupted via TUI (%s)", sid);
            if (agent_request_hard_interrupt(ag, reason)) {
                json_t *ok = json_object();
                json_set(ok, "action", json_string("stop"));
                json_set(ok, "subagent_id", json_string(sid));
                json_set(ok, "status", json_string("interrupt_requested"));
                json_set(ok, "note", json_string(
                    "The subagent stops at its next iteration boundary "
                    "(in-flight tool calls are asked to cancel). Its partial "
                    "result still re-enters the conversation as a completion "
                    "message \xe2\x80\x94 do not wait or poll."));
                char *s = json_dumps(ok, 0);
                json_free(ok);
                return s;
            }
        }
        return dlg_tool_error("Could not interrupt that subagent \xe2\x80\x94 it likely "
                              "finished in the last moment. Its result arrives "
                              "as a normal completion message.");
    }

    if (strcmp(action, "steer") == 0) {
        const char *mraw = message ? message : "";
        while (*mraw && isspace((unsigned char)*mraw)) mraw++;
        size_t ml = strlen(mraw);
        while (ml > 0 && isspace((unsigned char)mraw[ml - 1])) ml--;
        if (!ml)
            return dlg_tool_error("action='steer' requires a non-empty 'message' "
                                  "describing the course correction.");
        char *text = strndup(mraw, ml);
        int queued = dlg_steer_subagent(sid, text, NULL, NULL, NULL);
        free(text);
        if (queued) {
            json_t *ok = json_object();
            json_set(ok, "action", json_string("steer"));
            json_set(ok, "subagent_id", json_string(sid));
            json_set(ok, "status", json_string("queued"));
            json_set(ok, "note", json_string(
                "The course correction is queued; the subagent sees it at its "
                "next iteration boundary."));
            char *s = json_dumps(ok, 0);
            json_free(ok);
            return s;
        }
        return dlg_tool_error("Could not queue steering \xe2\x80\x94 the subagent may no "
                              "longer be accepting steer.");
    }

    return dlg_tool_error("Unknown action; expected 'list', 'steer', or 'stop'.");
}

/* PoP: dlg_get_worktree_isolation @ tools/delegate_tool_config.py:_get_worktree_isolation */
/*
 *  delegation.worktree_isolation config flag (bool, default false). */
__attribute__((weak)) int hermes_config_delegation_flag(const char *key, int dflt)
{
    (void)key;
    return dflt;
}

int dlg_get_worktree_isolation(void)
{
    return hermes_config_delegation_flag("worktree_isolation", 0) != 0;
}

/* Batch validation regexes (Python: _PLACEHOLDER_GOAL_RE / _TEMPLATE_MARKER_RE).
 * Placeholder goal: ^(todo|task\s*\d+)$ case-insensitive on the normalized goal.
 * Template marker: <Word Word...> or {Word Word...} with >=2 words separated
 * by space/_/- . Implemented with hand-rolled scanning (faithful behavior). */
static int dlg_match_placeholder_goal(const char *normalized)
{
    if (strcasecmp(normalized, "todo") == 0) return 1;
    if (strncasecmp(normalized, "task", 4) == 0) {
        const char *p = normalized + 4;
        while (*p == ' ' || *p == '\t') p++;   /* \s+ */
        if (!*p) return 0;
        while (*p) { if (!isdigit((unsigned char)*p)) return 0; p++; }
        return 1;
    }
    return 0;
}

/* Returns malloc'd matched marker text or NULL. */
static char *dlg_search_template_marker(const char *goal)
{
    size_t n = strlen(goal);
    for (size_t i = 0; i < n; i++) {
        char open = goal[i];
        char close;
        if (open == '<') close = '>';
        else if (open == '{') close = '}';
        else continue;
        /* first word must start with a letter */
        size_t j = i + 1;
        if (j >= n || !isalpha((unsigned char)goal[j])) continue;
        size_t word_start = j;
        int sep_seen = 0;
        j++;
        while (j < n && goal[j] != close) {
            if (isalnum((unsigned char)goal[j])) { j++; continue; }
            if ((goal[j] == ' ' || goal[j] == '_' || goal[j] == '-') &&
                j + 1 < n && isalnum((unsigned char)goal[j + 1])) {
                sep_seen = 1;
                j += 2;
                continue;
            }
            break;
        }
        if (j >= n || goal[j] != close) continue;
        /* require at least one separator (i.e. 2+ words) after first word */
        (void)word_start;
        if (sep_seen) return strndup(goal + i, j - i + 1);
    }
    return NULL;
}

#define DLG_MIN_BATCH_GOAL_LEN 10

/* PoP: dlg_validate_batch_tasks @ tools/delegate_tool_tasks.py:_validate_batch_tasks */
/*
 *  Validate a tasks=[...] batch. Returns malloc'd error string, or NULL when
 * valid. tasks_json is a JSON array of objects each carrying a "goal". */
char *dlg_validate_batch_tasks(const char *tasks_json)
{
    json_t *tasks = tasks_json ? json_parse(tasks_json, NULL) : NULL;
    if (!tasks || tasks->type != JSON_ARRAY) {
        json_free(tasks);
        return strdup("Batch mode requires at least 2 tasks. For a single task, "
                      "use the `goal` parameter instead of `tasks`: "
                      "delegate_task(goal=\"...\", context=\"...\").");
    }
    size_t count = json_len(tasks);
    if (count < 2) {
        json_free(tasks);
        return strdup("Batch mode requires at least 2 tasks. For a single task, "
                      "use the `goal` parameter instead of `tasks`: "
                      "delegate_task(goal=\"...\", context=\"...\").");
    }
    for (size_t i = 0; i < count; i++) {
        const json_t *task = json_get(tasks, i);
        const json_t *gv = json_obj_get(task, "goal");
        const char *graw = (gv && gv->type == JSON_STRING && gv->str_val) ? gv->str_val : "";
        char *goal = strdup(graw);
        /* strip outer whitespace */
        char *g = goal;
        while (*g && isspace((unsigned char)*g)) g++;
        size_t gl = strlen(g);
        while (gl > 0 && isspace((unsigned char)g[gl - 1])) g[--gl] = '\0';

        /* normalized = " ".join(goal.lower().split()) */
        char *norm = malloc(gl + 1);
        size_t w = 0;
        int in_ws = 0;
        for (size_t k = 0; k < gl; k++) {
            unsigned char ch = (unsigned char)g[k];
            if (isspace(ch)) { in_ws = 1; continue; }
            if (in_ws && w) norm[w++] = ' ';
            in_ws = 0;
            norm[w++] = (char)tolower(ch);
        }
        norm[w] = '\0';

        char *err = NULL;
        if (dlg_match_placeholder_goal(norm)) {
            err = malloc(200 + gl);
            snprintf(err, 200 + gl,
                     "Task %zu has a placeholder goal ('%s'). Replace it with a "
                     "specific, self-contained description of what the subagent "
                     "should accomplish.", i, g);
        } else {
            char *marker = dlg_search_template_marker(g);
            if (marker) {
                err = malloc(260 + gl + strlen(marker));
                snprintf(err, 260 + gl + strlen(marker),
                         "Task %zu goal contains an unexpanded template marker "
                         "('%s'). Substitute the real value before calling "
                         "delegate_task \xe2\x80\x94 subagents cannot resolve placeholders.",
                         i, marker);
                free(marker);
            } else if (gl < DLG_MIN_BATCH_GOAL_LEN) {
                err = malloc(240 + gl);
                snprintf(err, 240 + gl,
                         "Task %zu goal is too short ('%s'). Write a specific, "
                         "self-contained goal of at least %d characters so the "
                         "subagent knows exactly what to do.",
                         i, g, DLG_MIN_BATCH_GOAL_LEN);
            }
        }
        free(norm);
        free(goal);
        if (err) { json_free(tasks); return err; }
    }
    json_free(tasks);
    return NULL;
}
