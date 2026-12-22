/*
 * computer_use_tool.c — C11 port of tools/computer_use_tool.py
 *
 * Shim for tool discovery. Registers `computer_use` with tools.registry.
 * The real implementation lives in src/tools/computer_use.c (the port of the
 * tools/computer_use/ package); this shim exists because the registry
 * auto-imports top-level tools/*.py modules — we need one to trigger the
 * registration, exactly as Python does.
 */

#define _POSIX_C_SOURCE 200809L

#include "computer_use_tool.h"
#include "registry.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Real implementation (src/tools/computer_use.c). */
extern char *handle_computer_use(const char *args_json, const char *task_id);
extern int cu_has_global_backend(void);
void cu_reset_global_backend(void);
/* src/slermes_cli/tools_config_cua.c — port of cua_backend.resolve_cua_driver_cmd */
char *cua_backend_resolve_cua_driver_cmd(const char *override);
/* src/tools/computer_use.c — port of schema.get_computer_use_schema */
char *computer_use_get_computer_use_schema(void);

/* Handler lambda: `lambda args, **kw: handle_computer_use(args, **kw)`. */
static char *computer_use_tool_handler(const char *args_json,
                                       const char *task_id) {
    return handle_computer_use(args_json, task_id);
}

bool computer_use_tool_register(void) {
    char *schema = computer_use_get_computer_use_schema();
    if (!schema) return false;
    /* Description is the shim's own registry.register description string,
     * verbatim from tools/computer_use_tool.py. requires_env=[]. */
    bool ok = registry_register_ex_full(
        "computer_use",
        "Universal desktop control via cua-driver (macOS, Windows, Linux). Works with any "
        "tool-capable model (Anthropic, OpenAI, OpenRouter, local vLLM, "
        "etc.). Background computer-use: does NOT steal the user's cursor "
        "or keyboard focus.",
        schema,
        "computer_use",
        computer_use_tool_handler,
        NULL,
        0,
        REGISTRY_DEFAULT_RESULT_SIZE_CHARS);
    free(schema);
    return ok;
}

char *computer_use_tool_handle_computer_use(const char *args_json,
                                            const char *task_id) {
    return handle_computer_use(args_json, task_id);
}

int computer_use_tool_check_computer_use_requirements(void) {
    /* sys.platform check: this C11 target is linux — always passes.
     * Remaining condition: cua-driver binary available (env override, PATH,
     * or known install paths). */
    char *cmd = cua_backend_resolve_cua_driver_cmd(NULL);
    if (!cmd) return 0;
    free(cmd);
    return 1;
}

int computer_use_tool_release_computer_use_session(const char *session_id) {
    (void)session_id;  /* C backend layer caches a single global backend */
    int had = cu_has_global_backend();
    cu_reset_global_backend();
    return had;
}

/* ── Fixture-shaped computer-use ports (batch 41) ──────────────────── */

/* PoP: cut41_capture_after_mode_json @ tools/computer_use/tool.py:_capture_after_mode */
/* fx = {"config": {...}|null, "raises": bool} */
char *cut41_capture_after_mode_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "raises") : NULL;
    if (rv && rv->type == JSON_BOOL && rv->bool_val) return strdup("som");
    const json_t *cfg = fx ? json_obj_get(fx, "config") : NULL;
    const json_t *cu = cfg && cfg->type == JSON_OBJECT ? json_obj_get(cfg, "computer_use") : NULL;
    const json_t *mv = cu && cu->type == JSON_OBJECT ? json_obj_get(cu, "capture_after_mode") : NULL;
    const char *raw = (mv && mv->type == JSON_STRING && mv->str_val && mv->str_val[0])
        ? mv->str_val : "som";
    char mode[128];
    {
        const char *q = raw;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        size_t len = strlen(q);
        while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                            q[len-1] == '\n' || q[len-1] == '\r')) len--;
        size_t pos = 0;
        for (size_t i = 0; i < len && pos + 1 < sizeof(mode); i++) {
            unsigned char c = (unsigned char)q[i];
            mode[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
        }
        mode[pos] = '\0';
    }
    if (strcmp(mode, "som") == 0 || strcmp(mode, "vision") == 0 || strcmp(mode, "ax") == 0)
        return strdup(mode);
    return strdup("som");
}

/* PoP: cut41_element_to_dict_json @ tools/computer_use/tool.py:_element_to_dict */
/* fx = {"index": int, "role": str, "label": str, "bounds": [..]|null, "app": str,
 *       "max_label": int, "bounds_unknown": bool} */
char *cut41_element_to_dict_json(const json_t *fx) {
    long long index = 0;
    long long max_label = 0;
    const char *role = "";
    const char *label = "";
    const char *app = "";
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "index");
        if (v && v->type == JSON_NUMBER) index = (long long)v->num_val;
        v = json_obj_get(fx, "max_label");
        if (v && v->type == JSON_NUMBER) max_label = (long long)v->num_val;
        v = json_obj_get(fx, "role");
        if (v && v->type == JSON_STRING && v->str_val) role = v->str_val;
        v = json_obj_get(fx, "label");
        if (v && v->type == JSON_STRING && v->str_val) label = v->str_val;
        v = json_obj_get(fx, "app");
        if (v && v->type == JSON_STRING && v->str_val) app = v->str_val;
    }
    /* label[:max] codepoints (ASCII fixtures) */
    size_t llen = strlen(label);
    /* python len() codepoints — byte count for ASCII; count cps for truncation flag */
    size_t cps = 0;
    for (size_t i = 0; label[i]; i++)
        if (((unsigned char)label[i] & 0xC0) != 0x80) cps++;
    size_t keep_bytes = llen;
    if (max_label >= 0 && cps > (size_t)max_label) {
        size_t cnt = 0, i = 0;
        while (label[i] && cnt < (size_t)max_label) {
            i++;
            while (label[i] && ((unsigned char)label[i] & 0xC0) == 0x80) i++;
            cnt++;
        }
        keep_bytes = i;
    }
    const json_t *bounds = fx ? json_obj_get(fx, "bounds") : NULL;
    const json_t *buv = fx ? json_obj_get(fx, "bounds_unknown") : NULL;
    bool unknown = buv && buv->type == JSON_BOOL && buv->bool_val;
    json_t *o = json_object();
    json_object_set(o, "index", json_int(index));
    json_object_set(o, "role", json_string(role));
    {
        char lab[4096];
        if (keep_bytes >= sizeof(lab)) keep_bytes = sizeof(lab) - 1;
        memcpy(lab, label, keep_bytes);
        lab[keep_bytes] = 0;
        json_object_set(o, "label", json_string(lab));
    }
    if (unknown || !bounds || bounds->type == JSON_NULL) {
        json_object_set(o, "bounds", json_null());
    } else {
        json_object_set(o, "bounds", json_copy(bounds));
    }
    json_object_set(o, "app", json_string(app));
    if ((long long)cps > max_label)
        json_object_set(o, "label_truncated", json_bool(true));
    char *out = json_dumps_default(o);
    json_free(o);
    return out;
}

static void cut41_py_repr(const char *s, char *buf, size_t bufsz) {
    /* python repr() for ASCII-ish strings: single quotes unless contains ' and not " */
    bool has_single = strchr(s, '\'') != NULL;
    bool has_double = strchr(s, '"') != NULL;
    char quote = (has_single && !has_double) ? '"' : '\'';
    size_t pos = 0;
    if (pos + 1 < bufsz) buf[pos++] = quote;
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == (unsigned char)quote || c == '\\') {
            if (pos + 2 < bufsz) { buf[pos++] = '\\'; buf[pos++] = (char)c; }
        } else if (c == '\n') { if (pos + 2 < bufsz) { buf[pos++] = '\\'; buf[pos++] = 'n'; } }
        else if (c == '\r') { if (pos + 2 < bufsz) { buf[pos++] = '\\'; buf[pos++] = 'r'; } }
        else if (c == '\t') { if (pos + 2 < bufsz) { buf[pos++] = '\\'; buf[pos++] = 't'; } }
        else if (c < 0x20 || c == 0x7F) {
            if (pos + 4 < bufsz) pos += (size_t)snprintf(buf + pos, bufsz - pos, "\\x%02x", c);
        } else {
            if (pos + 1 < bufsz) buf[pos++] = s[i];
        }
    }
    if (pos + 1 < bufsz) buf[pos++] = quote;
    buf[pos] = '\0';
}

/* PoP: cut41_format_elements_json @ tools/computer_use/tool.py:_format_elements */
/* fx = {"elements": [{"index","role","label","bounds","app","bounds_unknown"}], "max_lines": int}
 * → lines joined by "\n" */
char *cut41_format_elements_json(const json_t *fx) {
    const json_t *els = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "elements") : NULL;
    const json_t *mv = fx ? json_obj_get(fx, "max_lines") : NULL;
    long long max_lines = (mv && mv->type == JSON_NUMBER) ? (long long)mv->num_val : 40;
    size_t cap = 16384, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    size_t n = els && els->type == JSON_ARRAY ? els->c.count : 0;
    size_t shown = n < (size_t)(max_lines > 0 ? max_lines : 0) ? n : (size_t)max_lines;
    if (max_lines < 0) shown = 0;
    for (size_t i = 0; i < shown; i++) {
        const json_t *e = els->c.items[i];
        long long index = 0;
        const char *role = "", *label = "", *app = "";
        if (e && e->type == JSON_OBJECT) {
            const json_t *v;
            v = json_obj_get(e, "index");
            if (v && v->type == JSON_NUMBER) index = (long long)v->num_val;
            v = json_obj_get(e, "role");
            if (v && v->type == JSON_STRING && v->str_val) role = v->str_val;
            v = json_obj_get(e, "label");
            if (v && v->type == JSON_STRING && v->str_val) label = v->str_val;
            v = json_obj_get(e, "app");
            if (v && v->type == JSON_STRING && v->str_val) app = v->str_val;
        }
        /* label.replace(chr(10),' ')[:60] then repr */
        char lab[2048];
        {
            size_t l = strlen(label);
            if (l > 60) l = 60;
            memcpy(lab, label, l);
            lab[l] = '\0';
            for (size_t j = 0; lab[j]; j++) if (lab[j] == '\n') lab[j] = ' ';
        }
        char repr[4096];
        cut41_py_repr(lab, repr, sizeof(repr));
        const json_t *buv = e && e->type == JSON_OBJECT ? json_obj_get(e, "bounds_unknown") : NULL;
        bool unknown = buv && buv->type == JSON_BOOL && buv->bool_val;
        char bounds_s[256];
        if (unknown) {
            snprintf(bounds_s, sizeof(bounds_s), "@ bounds-unknown (click by element index)");
        } else {
            const json_t *b = e && e->type == JSON_OBJECT ? json_obj_get(e, "bounds") : NULL;
            char *bj = b ? json_dumps_default(b) : strdup("None");
            snprintf(bounds_s, sizeof(bounds_s), "@ %s", bj);
            free(bj);
        }
        char *line = NULL;
        if (app[0]) asprintf(&line, "  #%lld %s %s %s [%s]", index, role, repr, bounds_s, app);
        else asprintf(&line, "  #%lld %s %s %s", index, role, repr, bounds_s);
        size_t ll = strlen(line);
        if (len + ll + 2 > cap) { cap = (len + ll + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (len) out[len++] = '\n';
        memcpy(out + len, line, ll);
        len += ll;
        out[len] = '\0';
        free(line);
    }
    if ((long long)n > max_lines) {
        char *line = NULL;
        asprintf(&line, "  ... +%lld more (call capture with app= to narrow)",
                 (long long)n - max_lines);
        size_t ll = strlen(line);
        if (len + ll + 2 > cap) { cap = (len + ll + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (len) out[len++] = '\n';
        memcpy(out + len, line, ll);
        len += ll;
        out[len] = '\0';
        free(line);
    }
    return out;
}

/* PoP: cut41_summarize_action_json @ tools/computer_use/tool.py:_summarize_action */
/* fx = {"action": str, "delivery_mode": str|null, "summary": str} */
char *cut41_summarize_action_json(const json_t *fx) {
    const char *action = "";
    const char *dm = NULL;
    if (fx && fx->type == JSON_OBJECT) {
        const json_t *v;
        v = json_obj_get(fx, "action");
        if (v && v->type == JSON_STRING && v->str_val) action = v->str_val;
        v = json_obj_get(fx, "delivery_mode");
        if (v && v->type == JSON_STRING && v->str_val) dm = v->str_val;
    }
    char *out = NULL;
    if (dm && strcmp(dm, "foreground") == 0)
        asprintf(&out, "%s [FOREGROUND \xe2\x80\x94 briefly raises the window / changes focus]", action);
    else
        asprintf(&out, "%s", action);
    return out;
}
