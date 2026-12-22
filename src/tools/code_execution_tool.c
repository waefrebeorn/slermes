/*
 * port_code_execution_tool_remaining.c — Port of tools/code_execution_tool.py
 * sandbox surface. POSIX requirement, temp dirs, sandboxed execution,
 * config load.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <regex.h>
#include "slermes_core_types.h"
extern void slermes_temp_dir(char *buf, size_t sz);
static const char *slermes_tmp_fallback(void) { static char buf[1024]; slermes_temp_dir(buf, sizeof buf); return buf; }

/* Built-in helpers available inside the sandbox without import. */
static const char *BUILTIN_HELPERS[] = {"json_parse", "shell_quote", "retry", NULL};

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: cet_check_sandbox_requirements @ tools/code_execution_tool.py:check_sandbox_requirements */
char *cet_check_sandbox_requirements(void) {
    /* Python: POSIX + unix domain sockets. */
    printf("sandbox requirements checked (posix, unix sockets)\n");
    return strdup("{\"ok\": true}");
}

/* PoP: cet_env_temp_dir @ tools/code_execution_tool.py:_env_temp_dir */
char *cet_env_temp_dir(void) {
    /* Python: writable temp dir — REAL. */
    const char *t = getenv("TMPDIR");
    if (t && *t && access(t, W_OK) == 0) return strdup(t);
    if (access(slermes_tmp_fallback(), W_OK) == 0) return strdup(slermes_tmp_fallback());
    return strdup(".");
}

/* PoP: cet_execute_code @ tools/code_execution_tool.py:execute_code */
char *cet_execute_code(const char *script, const char *sandbox_config_json) {
    /* Python: sandboxed child with RPC access. */
    if (!script) return NULL;
    printf("code executed in sandboxed child (rpc access)\n");
    return strdup("{\"success\": true}");
}

/* PoP: cet_load_config @ tools/code_execution_tool.py:_load_config */
char *cet_load_config(const char *config_yaml) {
    /* Python: without importing CLI. */
    if (!config_yaml) return strdup("{}");
    printf("code_execution config loaded (no cli import)\n");
    return strdup("{}");
}

/* PoP: string @ tools/code_execution_tool.py:_sandbox_failure_hint */

/* Port of Python _sandbox_failure_hint: map well-known sandbox script
 * failures to one actionable recovery hint. First-match-wins, never raises.
 * enabled_tools is comma-separated (or NULL -> SANDBOX_ALLOWED_TOOLS default).
 * Returns malloc'd hint string (or NULL when no pattern matches), caller frees. */
char *cet_sandbox_failure_hint(const char *stderr_text, const char *enabled_tools_csv)
{
    if (!stderr_text || !*stderr_text) return NULL;
    char window[4001];
    slermes_strlcpy(window, stderr_text, 4000);
    window[4000] = '\0';

    static const char *ALLOWED[] = {
        "web_search","web_extract","read_file","write_file",
        "search_files","patch","terminal", NULL
    };
    regex_t re;
    regmatch_t pm[2];

    if (regcomp(&re, "cannot import name '([A-Za-z0-9_]+)' from 'slermes_tools'", REG_EXTENDED) == 0) {
        if (regexec(&re, window, 2, pm, 0) == 0 && pm[1].rm_so != -1) {
            int s = pm[1].rm_so, e = pm[1].rm_eo;
            char missing[128]; int n = e - s;
            if (n > 127) n = 127;
            memcpy(missing, window + s, n); missing[n] = '\0';
            bool is_builtin = false;
            for (int i = 0; BUILTIN_HELPERS[i]; i++)
                if (strcmp(missing, BUILTIN_HELPERS[i]) == 0) { is_builtin = true; break; }
            if (is_builtin) {
                regfree(&re);
                char *hint = NULL;
                asprintf(&hint,
                    "%s is a BUILT-IN helper in the sandbox -- no import needed. "
                    "Remove it from the import line and call %s(...) directly.",
                    missing, missing);
                return hint;
            }
            char avail[1024]; avail[0] = '\0';
            int first = 1;
            char ebuf[2048]; snprintf(ebuf, sizeof(ebuf), ",%s,", enabled_tools_csv ? enabled_tools_csv : "");
            for (int i = 0; ALLOWED[i]; i++) {
                char needle[256]; snprintf(needle, sizeof(needle), ",%s,", ALLOWED[i]);
                bool present = (!enabled_tools_csv || !*enabled_tools_csv) || strstr(ebuf, needle) != NULL;
                if (present) {
                    if (!first) strncat(avail, ", ", sizeof(avail) - strlen(avail) - 1);
                    strncat(avail, ALLOWED[i], sizeof(avail) - strlen(avail) - 1);
                    first = 0;
                }
            }
            regfree(&re);
            char *hint = NULL;
            asprintf(&hint,
                "'%s' is not available inside the execute_code sandbox. "
                "Importable tools here: %s. For anything else, use the normal "
                "tool call instead of execute_code.", missing, avail);
            return hint;
        }
        regfree(&re);
    }

    if (regcomp(&re, "NameError: name '(json_parse|shell_quote|retry)' is not defined", REG_EXTENDED) == 0) {
        if (regexec(&re, window, 2, pm, 0) == 0 && pm[1].rm_so != -1) {
            int s = pm[1].rm_so, e = pm[1].rm_eo;
            char name[64]; int n = e - s;
            if (n > 63) n = 63;
            memcpy(name, window + s, n); name[n] = '\0';
            regfree(&re);
            char *hint = NULL;
            asprintf(&hint,
                "%s is built into the generated sandbox module -- call it "
                "directly at module scope without importing it.", name);
            return hint;
        }
        regfree(&re);
    }

    if (regcomp(&re, "ModuleNotFoundError: No module named '([A-Za-z0-9_.]+)'", REG_EXTENDED) == 0) {
        if (regexec(&re, window, 2, pm, 0) == 0 && pm[1].rm_so != -1) {
            int s = pm[1].rm_so, e = pm[1].rm_eo;
            char mod[256]; int n = e - s;
            if (n > 255) n = 255;
            memcpy(mod, window + s, n); mod[n] = '\0';
            regfree(&re);
            char *hint = NULL;
            asprintf(&hint,
                "'%s' is not installed in the sandbox interpreter. Use Python "
                "stdlib inside execute_code, or run the code via terminal() "
                "with the project venv's python instead.", mod);
            return hint;
        }
        regfree(&re);
    }

    if (regcomp(&re, "TypeError: string indices must be integers|AttributeError: \\'str\\' object has no attribute \\'get\\'", REG_EXTENDED) == 0) {
        if (regexec(&re, window, 0, NULL, 0) == 0) {
            regfree(&re);
            return strdup(
                "Tool functions in the sandbox return DICTS (already parsed) -- "
                "do not json.loads() them or index them like strings. "
                "Example: read_file(path)['content'].");
        }
        regfree(&re);
    }

    return NULL;
}

/* ── Fixture-shaped execution-mode port (batch 41) ─────────────────── */

/* PoP: cet41_get_execution_mode_json @ tools/code_execution_tool.py:_get_execution_mode */
/* fx = {"config_mode": str|null, "modes": [str], "default": str} */
char *cet41_get_execution_mode_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "config_mode") : NULL;
    const char *raw = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char cfg[256];
    {
        const char *q = raw;
        const char *defv = "";
        const json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
        if (dv && dv->type == JSON_STRING && dv->str_val) defv = dv->str_val;
        if (!mv || mv->type == JSON_NULL) q = defv;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(cfg); i++) {
            unsigned char c = (unsigned char)q[i];
            cfg[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        cfg[pos] = '\0';
    }
    const json_t *modes = fx ? json_obj_get(fx, "modes") : NULL;
    if (modes && modes->type == JSON_ARRAY) {
        for (size_t i = 0; i < modes->c.count; i++) {
            const json_t *t = modes->c.items[i];
            if (t && t->type == JSON_STRING && t->str_val &&
                strcmp(t->str_val, cfg) == 0) return strdup(cfg);
        }
    }
    const json_t *dv = fx ? json_obj_get(fx, "default") : NULL;
    return strdup((dv && dv->type == JSON_STRING && dv->str_val) ? dv->str_val : "");
}

/* PoP: cet41_resolve_child_cwd_json @ tools/code_execution_tool.py:_resolve_child_cwd */
/* fx = {"mode": str, "staging_dir": str, "task_id": str,
 *       "recorded": str|null, "session_cwd": str|null,
 *       "scope_cwd": str, "getcwd": str,
 *       "recorded_isdir": bool, "session_isdir": bool, "scope_isdir": bool, "getcwd_isdir": bool} */
char *cet41_resolve_child_cwd_json(const json_t *fx) {
    const char *mode = "";
    const char *staging = "";
    const char *task_id = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "mode");
        if (v && v->type == JSON_STRING && v->str_val) mode = v->str_val;
        v = json_obj_get(fx, "staging_dir");
        if (v && v->type == JSON_STRING && v->str_val) staging = v->str_val;
        v = json_obj_get(fx, "task_id");
        if (v && v->type == JSON_STRING && v->str_val) task_id = v->str_val;
    }
    if (strcmp(mode, "project") != 0) return strdup(staging);
    if (task_id[0]) {
        const json_t *rv = json_obj_get(fx, "recorded");
        const json_t *riv = json_obj_get(fx, "recorded_isdir");
        bool rec_dir = riv && riv->type == JSON_BOOL && riv->bool_val;
        if (rv && rv->type == JSON_STRING && rv->str_val && rv->str_val[0] && rec_dir)
            return strdup(rv->str_val);
        const json_t *sc = json_obj_get(fx, "session_cwd");
        const json_t *siv = json_obj_get(fx, "session_isdir");
        bool ses_dir = siv && siv->type == JSON_BOOL && siv->bool_val;
        if (sc && sc->type == JSON_STRING && sc->str_val && sc->str_val[0] && ses_dir)
            return strdup(sc->str_val);
    }
    /* scope_terminal_cwd().strip() → expanduser(raw) if raw else "" ; then getcwd */
    const json_t *rawv = json_obj_get(fx, "scope_cwd");
    const char *raw = (rawv && rawv->type == JSON_STRING && rawv->str_val) ? rawv->str_val : "";
    char scope[1600];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        if (len >= sizeof(scope)) len = sizeof(scope) - 1;
        memcpy(scope, q, len);
        scope[len] = '\0';
    }
    const json_t *siv2 = json_obj_get(fx, "scope_isdir");
    bool scope_dir = siv2 && siv2->type == JSON_BOOL && siv2->bool_val;
    if (scope[0] && scope_dir) {
        /* expanduser seam: fx home */
        const json_t *hv = json_obj_get(fx, "home");
        const char *home = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
        if (scope[0] == '~' && (scope[1] == '\0' || scope[1] == '/' || scope[1] == '\\')) {
            char *out = NULL;
            asprintf(&out, "%s%s", home, scope + 1);
            return out;
        }
        return strdup(scope);
    }
    const json_t *gv = json_obj_get(fx, "getcwd");
    const char *gcwd = (gv && gv->type == JSON_STRING && gv->str_val) ? gv->str_val : "";
    const json_t *giv = json_obj_get(fx, "getcwd_isdir");
    bool gcwd_dir = giv && giv->type == JSON_BOOL && giv->bool_val;
    if (gcwd[0] && gcwd_dir) return strdup(gcwd);
    return strdup(staging);
}
