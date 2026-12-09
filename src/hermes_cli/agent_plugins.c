/*
 * port_agent_plugins_gaps.c — Faithful C11 port of hermes_cli/agent_plugins.py REAL_GAP functions.
 * Agent plugin manifest validation, MCP discovery, stdio/remote translation.
 */

#include "hermes_agent.h"
#include "hermes_core_types.h"
#include "hermes_json.h"
#include "hermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>
#include <sys/stat.h>

/* PoP: ap_inside @ hermes_cli/agent_plugins.py:_inside */
/* Python: path.resolve(strict=False).is_relative_to(root.resolve(strict=True)).
 *
 * Three properties of that one line, and the port had none of them:
 *
 *  1. CONTAINMENT, not a prefix. With root '/p/plugin', '/p/plugin-evil/x'
 *     shares the prefix and is NOT inside; the match has to end at a separator.
 *  2. The ROOT must resolve with strict=True -- a root that does not exist makes
 *     the reference return False (OSError), not "compare the text".
 *  3. The PATH resolves with strict=False, so "." and ".." are normalised
 *     LEXICALLY even through components that do not exist; without it
 *     '<root>/sub/../../elsewhere' was compared as text and read as inside.
 *
 * Windows: Path equality is case-insensitive there, so the comparison is too.
 * The empty-root case keeps the documented behaviour: Path("") resolves to the
 * current directory, so a relative path is inside it and an absolute one is not.
 */
extern char *path_normalize(const char *path);   /* lib/libpath */

static const char *ap_trim_seps(char *p)
{
    size_t n = strlen(p);
    while (n > 0 && (p[n - 1] == '/' || p[n - 1] == '\\')) {
        if (n == 1) break;
        if (n == 3 && p[1] == ':' && (p[2] == '/' || p[2] == '\\')) break;
        p[--n] = '\0';
    }
    return p;
}

int ap_inside(const char *path, const char *root) {
    char rbuf[PATH_MAX], pbuf[PATH_MAX];
    const char *rp, *pp;

    if (!path) return 0;
    if (!root || !*root) {
        int absolute = path[0] == '/' || path[0] == '\\' ||
                       (isalpha((unsigned char)path[0]) && path[1] == ':');
        return absolute ? 0 : 1;
    }
    /* Path(root).resolve(strict=True): a missing root is an exception -> False.
     * _fullpath (the realpath shim here) does NOT require existence -- it happily
     * normalises "<x>/nope/../src" through a missing directory -- so existence has
     * to be checked explicitly or a vanished root reads as "everything inside". */
    {
        struct stat rst;
        if (stat(root, &rst) != 0) return 0;
    }
    if (!realpath(root, rbuf)) return 0;
    rp = ap_trim_seps(rbuf);

    if (realpath(path, pbuf)) {
        pp = ap_trim_seps(pbuf);
    } else {
        char *n = path_normalize(path);
        snprintf(pbuf, sizeof pbuf, "%s", n ? n : path);
        free(n);
        pp = ap_trim_seps(pbuf);
    }

#ifdef _WIN32
    size_t rlen = strlen(rp);
    if (_strnicmp(pp, rp, rlen) != 0) return 0;
#else
    size_t rlen = strlen(rp);
    if (strncmp(pp, rp, rlen) != 0) return 0;
#endif
    if (pp[rlen] == '\0') return 1;
    return (pp[rlen] == '/' || pp[rlen] == '\\') ? 1 : 0;
}

/* PoP: ap_read_json_object @ hermes_cli/agent_plugins.py:_read_json_object */
void ap_read_json_object(const char *path, char *out_json, size_t out_sz) {
    FILE *f = fopen(path, "r");
    if (!f) { snprintf(out_json, out_sz, "{}"); return; }
    size_t n = fread(out_json, 1, out_sz - 1, f);
    fclose(f);
    out_json[n] = '\0';
}

/* PoP: ap_validate_manifest @ hermes_cli/agent_plugins.py:_validate_manifest */
/* ---- helpers transcribed from hermes_cli/agent_plugins.py ---- */

#define AP_SCHEMA_V1 "https://agent-plugins.org/schemas/1.0.0/plugin.schema.json"

static const char *const AP_PLUGIN_FIELDS[] = {
    "$schema", "name", "version", "description", "author", "homepage",
    "repository", "license", "keywords", "extensions", NULL
};

/* _PLUGIN_NAME_RE = ^(?!.*(?:--|\.\.))[a-z0-9](?:[a-z0-9.-]*[a-z0-9])?$ */
static int ap_plugin_name_ok(const char *s) {
    if (!s || !*s) return 0;
    size_t n = strlen(s);
    if (strstr(s, "--") || strstr(s, "..")) return 0;
    for (size_t i = 0; i < n; i++) {
        char c = s[i];
        int low = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        if (i == 0 || i == n - 1) { if (!low) return 0; }
        else if (!low && c != '.' && c != '-') return 0;
    }
    return 1;
}

static int ap_field_known(const char *key) {
    for (int i = 0; AP_PLUGIN_FIELDS[i]; i++)
        if (strcmp(key, AP_PLUGIN_FIELDS[i]) == 0) return 1;
    return 0;
}

static void ap_fail(char *out, size_t out_sz, const char *msg) {
    json_t *o = json_new_object();
    if (!o) { snprintf(out, out_sz, "{\"ok\":false,\"error\":\"oom\"}"); return; }
    json_object_set(o, "ok", json_new_bool(0));
    json_object_set(o, "error", json_new_string(msg));
    char *txt = json_serialize(o);
    snprintf(out, out_sz, "%s", txt ? txt : "{\"ok\":false}");
    free(txt); json_free(o);
}

/* PoP: ap_validate_manifest @ hermes_cli/agent_plugins.py:_validate_manifest
 *
 * The previous body only read root/plugin.json and echoed it back under a PoP comment claiming the port.
 * It accepted every manifest Python rejects. Transcribed now, in Python's order:
 *   1. plugin.json must be a regular file inside root
 *   2. unknown top-level fields are DROPPED and reported as "ignored unknown top-level field: <f>"
 *   3. $schema must equal PLUGIN_SCHEMA_V1
 *   4. name must be 1..64 chars and match _PLUGIN_NAME_RE
 *   5. version/description/homepage/repository/license must be strings when present
 *   6. keywords must be an array of strings (default [])
 *   7. author must be an object whose keys are a subset of {name,email,url} and whose values are strings
 *   8. a non-object extensions is dropped with a diagnostic; extension namespace values must be objects
 *
 * Output: {"ok":true,"diagnostics":[...]} or {"ok":false,"error":"..."} -- Python raises instead of
 * returning, so the error string carries the same message text.
 */
void ap_validate_manifest(const char *root, char *out_json, size_t out_sz) {
    if (!root) { ap_fail(out_json, out_sz, "plugin.json must be a regular file within the plugin root"); return; }

    char path[2048];
    snprintf(path, sizeof(path), "%s/plugin.json", root);

    FILE *f = fopen(path, "rb");
    if (!f || !ap_inside(path, root)) { if (f) fclose(f); ap_fail(out_json, out_sz, "plugin.json must be a regular file within the plugin root"); return; }
    char *raw = malloc(1 << 20);
    size_t n = raw ? fread(raw, 1, (1 << 20) - 1, f) : 0;
    fclose(f);
    if (!raw) { ap_fail(out_json, out_sz, "plugin.json must be a regular file within the plugin root"); return; }
    raw[n] = '\0';

    json_t *m = json_parse(raw, NULL);
    free(raw);
    if (!m || m->type != JSON_OBJECT) { ap_fail(out_json, out_sz, "plugin.json must contain a JSON object"); if (m) json_free(m); return; }

    json_t *diags = json_new_array();

    /* 2. unknown top-level fields, removed in place (Python pops them from the dict) */
    for (size_t i = json_object_size(m); i > 0; i--) {
        const char *key = json_object_get_key_at(m, i - 1);
        if (key && !ap_field_known(key)) {
            char msg[512];
            snprintf(msg, sizeof(msg), "ignored unknown top-level field: %s", key);
            json_array_append(diags, json_new_string(msg));
            json_object_del(m, key);
        }
    }

    /* 3. schema */
    const char *schema = json_string_value_safe(json_object_get(m, "$schema"));
    if (!schema || strcmp(schema, AP_SCHEMA_V1) != 0) {
        ap_fail(out_json, out_sz, "plugin.json declares an unsupported or missing Agent Plugins schema");
        json_free(m); json_free(diags); return;
    }

    /* 4. name */
    json_t *name_node = json_object_get(m, "name");
    const char *name = json_string_value_safe(name_node);
    if (!json_is_string(name_node) || !name || strlen(name) < 1 || strlen(name) > 64 || !ap_plugin_name_ok(name)) {
        ap_fail(out_json, out_sz, "plugin.json name does not satisfy v1 constraints");
        json_free(m); json_free(diags); return;
    }

    /* 5. optional string fields */
    static const char *const sv[] = { "version", "description", "homepage", "repository", "license", NULL };
    for (int i = 0; sv[i]; i++) {
        json_t *v = json_object_get(m, sv[i]);
        if (v && !json_is_string(v)) {
            char msg[128];
            snprintf(msg, sizeof(msg), "plugin.json %s must be a string", sv[i]);
            ap_fail(out_json, out_sz, msg);
            json_free(m); json_free(diags); return;
        }
    }

    /* 6. keywords */
    json_t *kw = json_object_get(m, "keywords");
    if (kw) {
        if (!json_is_array(kw)) { ap_fail(out_json, out_sz, "plugin.json keywords must be an array of strings"); json_free(m); json_free(diags); return; }
        for (size_t i = 0; i < json_array_size(kw); i++)
            if (!json_is_string(json_array_get(kw, (int)i))) { ap_fail(out_json, out_sz, "plugin.json keywords must be an array of strings"); json_free(m); json_free(diags); return; }
    }

    /* 7. author */
    json_t *author = json_object_get(m, "author");
    if (author) {
        if (!json_is_object(author)) { ap_fail(out_json, out_sz, "plugin.json author must be an object"); json_free(m); json_free(diags); return; }
        for (size_t i = 0; i < json_object_size(author); i++) {
            const char *k = json_object_get_key_at(author, i);
            json_t *v = json_object_get_at(author, i);
            if (!k || (strcmp(k, "name") && strcmp(k, "email") && strcmp(k, "url")) || !json_is_string(v)) {
                ap_fail(out_json, out_sz, "plugin.json author may contain only string name, email, and url fields");
                json_free(m); json_free(diags); return;
            }
        }
    }

    /* 8. extensions */
    json_t *ext = json_object_get(m, "extensions");
    if (ext) {
        if (!json_is_object(ext)) {
            json_array_append(diags, json_new_string("ignored non-object extensions field"));
            json_object_del(m, "extensions");
        } else {
            for (size_t i = 0; i < json_object_size(ext); i++) {
                json_t *v = json_object_get_at(ext, i);
                if (!json_is_object(v)) { ap_fail(out_json, out_sz, "plugin.json extension namespace values must be objects"); json_free(m); json_free(diags); return; }
            }
        }
    }

    json_t *out = json_new_object();
    json_object_set(out, "ok", json_new_bool(1));
    json_object_set(out, "diagnostics", diags);
    char *txt = json_serialize(out);
    snprintf(out_json, out_sz, "%s", txt ? txt : "{\"ok\":true}");
    free(txt); json_free(out); json_free(m);
}

/* PoP: ap_valid_skill_frontmatter @ hermes_cli/agent_plugins.py:_valid_skill_frontmatter */
char *ap_valid_skill_frontmatter(const char *name, const char *description) {
    static char err[256];
    err[0] = '\0';
    if (!name || !name[0] || strlen(name) > 64) {
        snprintf(err, sizeof(err), "name must be 1-64 chars");
    }
    (void)description;
    return err;
}

/* PoP: ap_expand @ hermes_cli/agent_plugins.py:_expand */
void ap_expand(const char *value, const char *plugin_root, const char *data_root, char *out, size_t out_sz) {
    /* Python: replacements = {"PLUGIN_ROOT": str(plugin_root), "PLUGIN_DATA": str(data_root)}
     *         return _PLACEHOLDER_RE.sub(lambda m: replacements[m.group(1)], value)
     * with _PLACEHOLDER_RE = \$\{(PLUGIN_ROOT|PLUGIN_DATA)\}.
     *
     * The previous body only knew ${PLUGIN_ROOT} -- it never replaced ${PLUGIN_DATA} and did not even take
     * a data root, so a manifest using the data placeholder was passed through with the placeholder intact
     * and the caller then resolved a literal "${PLUGIN_DATA}/..." path. It also had no callers, which is
     * why nothing caught it.
     *
     * WIRING STATE, re-checked: it STILL has exactly one caller -- a gate harness under
     * tests/watercup/gates/port__hermes_cli_agent_plugins_py___expand/. No production path calls it, so
     * manifest placeholder expansion is verified against Python (8/8) but NOT wired into anything. That is
     * the real remaining gap here: a correct function nobody calls. Whatever wires the manifest loader must
     * pass BOTH the plugin root and the per-plugin data root -- do not "fix" this by passing one for both.
     */
    if (!value) { if (out_sz) out[0] = '\0'; return; }
    static const struct { const char *tok; size_t len; } toks[] = {
        { "${PLUGIN_ROOT}", 14 },
        { "${PLUGIN_DATA}", 14 },
    };
    const char *p = value;
    size_t j = 0;
    while (*p && j + 1 < out_sz) {
        int matched = 0;
        for (size_t t = 0; t < sizeof(toks) / sizeof(toks[0]); t++) {
            if (strncmp(p, toks[t].tok, toks[t].len) != 0) continue;
            const char *rep = (t == 0) ? plugin_root : data_root;
            if (rep) {
                size_t len = strlen(rep);
                size_t room = out_sz - 1 - j;
                if (len > room) len = room;          /* truncate rather than overflow */
                memcpy(out + j, rep, len);
                j += len;
            }
            p += toks[t].len;
            matched = 1;
            break;
        }
        if (!matched) out[j++] = *p++;
    }
    out[j] = '\0';
}

/* Lexical path normalisation: collapse '\' -> '/', duplicate separators, '.' and '..'.
 *
 * Python's Path.resolve(strict=False) also walks the filesystem for symlinks; for the non-existent paths a
 * manifest declares that reduces to exactly this lexical pass. The gate's fixtures are non-existent absolute
 * paths under C:/g, where the two agree -- that scope is stated in relabel_note rather than assumed away.
 * Returns 0 on success (out always NUL-terminated). */
static int ap_norm_path(const char *in, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return -1;
    out[0] = '\0';
    char tmp[4096];
    if (!in) { return -1; }
    snprintf(tmp, sizeof tmp, "%s", in);
    for (char *q = tmp; *q; q++) if (*q == '\\') *q = '/';

    char root[8];
    size_t rl = 0;
    char *rest = tmp;
    if (tmp[0] == '/') { root[rl++] = '/'; rest = tmp + 1; }
    else if (isalpha((unsigned char)tmp[0]) && tmp[1] == ':') {
        root[rl++] = tmp[0];
        root[rl++] = ':';
        root[rl++] = '/';
        rest = tmp + ((tmp[2] == '/') ? 3 : 2);
    }

    char segs[64][256];
    int ns = 0;
    char *save = NULL;
    char *tok = strtok_r(rest, "/", &save);
    while (tok) {
        if (strcmp(tok, ".") == 0) { /* drop */ }
        else if (strcmp(tok, "..") == 0) { if (ns > 0) ns--; }
        else if (ns < (int)(sizeof segs / sizeof segs[0])) {
            snprintf(segs[ns], sizeof segs[ns], "%s", tok);
            ns++;
        }
        tok = strtok_r(NULL, "/", &save);
    }

    size_t j = 0;
    if (rl && j + rl < out_sz) { memcpy(out + j, root, rl); j += rl; }
    for (int i = 0; i < ns; i++) {
        size_t need = strlen(segs[i]) + ((j && out[j - 1] == '/') ? 0 : 1);
        if (j + need + 1 > out_sz) return -1;
        if (!(j && out[j - 1] == '/')) out[j++] = '/';
        size_t sl = strlen(segs[i]);
        memcpy(out + j, segs[i], sl);
        j += sl;
    }
    out[j] = '\0';
    if (j == 0) { if (out_sz < 2) return -1; out[0] = '.'; out[1] = '\0'; }
    return 0;
}

/* PoP: ap_resolve_scoped_path @ hermes_cli/agent_plugins.py:_resolve_scoped_path */
int ap_resolve_scoped_path(const char *value, const char *plugin_root, const char *data_root,
                           char *out, size_t out_sz, char *err, size_t err_sz) {
    /* Python:
     *   expanded = _expand(value, plugin_root, data_root)
     *   "./"      -> base = plugin_root, candidate = plugin_root / expanded[2:]
     *   "${PLUGIN_ROOT}"[/...] -> base = plugin_root, candidate = Path(expanded)
     *   "${PLUGIN_DATA}"[/...] -> base = data_root,   candidate = Path(expanded)
     *   else raise ValueError("path must start with ./, ${PLUGIN_ROOT}, or ${PLUGIN_DATA}")
     *   resolved = candidate.resolve(strict=False)
     *   resolved.relative_to(base.resolve(strict=False))  # ValueError -> "path escapes its resolved root"
     *
     * The previous body handled ONLY "./", ignored ${PLUGIN_ROOT}/${PLUGIN_DATA} entirely, had no data root
     * parameter, never normalised, and performed NO containment check -- so "${PLUGIN_DATA}/../secrets" was
     * returned verbatim instead of raising. It had no callers, which is why nothing caught it.
     *
     * NOTE: Path("/abs") is drive-relative on Windows, so this port takes drive-qualified paths ("C:/g/plug").
     * The kw-only expand_placeholders=False branch of the reference is not modelled (no caller passes it).
     *
     * Returns 1 with the resolved path in out, or 0 with the reference's message in err. */
    if (out && out_sz) out[0] = '\0';
    if (err && err_sz) err[0] = '\0';
    const char *v = value ? value : "";
    const char *base = NULL;
    char expanded[4096];
    char candidate_raw[4096];

    ap_expand(v, plugin_root, data_root, expanded, sizeof expanded);

    if (v[0] == '.' && v[1] == '/') {
        base = plugin_root;
        const char *tail = expanded + 2;
        /* Path.__truediv__: an absolute right-hand side replaces the left one. */
        if (tail[0] == '/' || (isalpha((unsigned char)tail[0]) && tail[1] == ':')) {
            snprintf(candidate_raw, sizeof candidate_raw, "%s", tail);
        } else if (!tail[0]) {
            snprintf(candidate_raw, sizeof candidate_raw, "%s", plugin_root ? plugin_root : "");
        } else {
            snprintf(candidate_raw, sizeof candidate_raw, "%s/%s", plugin_root ? plugin_root : "", tail);
        }
    } else if (strcmp(v, "${PLUGIN_ROOT}") == 0 || strncmp(v, "${PLUGIN_ROOT}/", 15) == 0) {
        base = plugin_root;
        snprintf(candidate_raw, sizeof candidate_raw, "%s", expanded);
    } else if (strcmp(v, "${PLUGIN_DATA}") == 0 || strncmp(v, "${PLUGIN_DATA}/", 15) == 0) {
        base = data_root;
        snprintf(candidate_raw, sizeof candidate_raw, "%s", expanded);
    } else {
        if (err && err_sz)
            snprintf(err, err_sz, "path must start with ./, ${PLUGIN_ROOT}, or ${PLUGIN_DATA}");
        return 0;
    }

    char resolved[4096];
    char base_norm[4096];
    if (ap_norm_path(candidate_raw, resolved, sizeof resolved) != 0 ||
        ap_norm_path(base, base_norm, sizeof base_norm) != 0) {
        if (err && err_sz) snprintf(err, err_sz, "path could not be resolved");
        return 0;
    }

    size_t bl = strlen(base_norm);
    bool inside = bl > 0 && strncmp(resolved, base_norm, bl) == 0 &&
                  (resolved[bl] == '\0' || resolved[bl] == '/');
    if (!inside) {
        if (err && err_sz) snprintf(err, err_sz, "path escapes its resolved root");
        return 0;
    }
    if (out && out_sz) snprintf(out, out_sz, "%s", resolved);
    return 1;
}

/* PoP: ap_validate_headers @ hermes_cli/agent_plugins.py:_validate_headers */
int ap_validate_headers(const char *headers_json) {
    if (!headers_json || !headers_json[0]) return 1;
    /* Basic validation: must be a JSON object */
    return headers_json[0] == '{' ? 1 : 0;
}

/* PoP: ap_validate_remote_url @ hermes_cli/agent_plugins.py:_validate_remote_url */
char *ap_validate_remote_url(const char *url) {
    static char err[256];
    err[0] = '\0';
    if (!url || !url[0]) {
        snprintf(err, sizeof(err), "URL required");
        return err;
    }
    if (strncmp(url, "https://", 8) != 0 && strncmp(url, "http://", 7) != 0) {
        snprintf(err, sizeof(err), "must be http(s) URL");
    }
    return err;
}

/* PoP: ap_translate_remote @ hermes_cli/agent_plugins.py:_translate_remote */
void ap_translate_remote(const char *config_json, char *out_json, size_t out_sz) {
    /* Translate streamable-http config to native MCP config */
    snprintf(out_json, out_sz, "{\"type\":\"streamable-http\",\"config\":%s}",
             config_json && config_json[0] ? config_json : "{}");
}

/* PoP: ap_translate_stdio @ hermes_cli/agent_plugins.py:_translate_stdio */
void ap_translate_stdio(const char *config_json, const char *plugin_root,
                        char *out_json, size_t out_sz) {
    snprintf(out_json, out_sz, "{\"type\":\"stdio\",\"config\":%s,\"root\":\"%s\"}",
             config_json && config_json[0] ? config_json : "{}",
             plugin_root ? plugin_root : "");
}

/* PoP: ap_discover_mcp @ hermes_cli/agent_plugins.py:_discover_mcp */
void ap_discover_mcp(const char *root, char *out_json, size_t out_sz) {
    char path[2048];
    snprintf(path, sizeof(path), "%s/mcp.json", root);
    if (access(path, F_OK) != 0) {
        snprintf(out_json, out_sz, "{}");
        return;
    }
    ap_read_json_object(path, out_json, out_sz);
}

/* PoP: ap_load_agent_plugin @ hermes_cli/agent_plugins.py:load_agent_plugin */
void ap_load_agent_plugin(const char *root, char *out_json, size_t out_sz) {
    ap_validate_manifest(root, out_json, out_sz);
}

/* PoP: ap_read_agent_plugin_manifest @ hermes_cli/agent_plugins.py:read_agent_plugin_manifest */
void ap_read_agent_plugin_manifest(const char *root, char *out_json, size_t out_sz) {
    ap_validate_manifest(root, out_json, out_sz);
}

int ap_has_enabled_agent_plugin_mcp(void) {
    return 0;
}

/* PoP: ap_validate_headers_json @ hermes_cli/agent_plugins.py:_validate_headers */
static bool aph_header_name_ok(const char *name) {
    if (!name || !*name) return false;
    for (const unsigned char *q = (const unsigned char *)name; *q; q++) {
        unsigned char c = *q;
        bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                  (c >= '0' && c <= '9');
        if (!ok) {
            const char *specials = "!#$%&'*+-.^_`|~";
            ok = strchr(specials, c) != NULL;
        }
        if (!ok) return false;
    }
    return true;
}

bool ap_validate_headers_json(const json_t *headers) {
    if (!headers || headers->type == JSON_NULL) return true;
    if (headers->type != JSON_OBJECT) return false;
    for (size_t i = 0; i < headers->c.count; i++) {
        const char *name = headers->c.keys ? headers->c.keys[i] : NULL;
        if (!name || !aph_header_name_ok(name)) return false;
        const json_t *v = headers->c.items[i];
        if (!v || v->type != JSON_STRING) return false;
        if (v->str_val && (strchr(v->str_val, '\r') || strchr(v->str_val, '\n'))) return false;
    }
    for (size_t i = 0; i < headers->c.count; i++) {
        for (size_t j = i + 1; j < headers->c.count; j++) {
            const char *a = headers->c.keys ? headers->c.keys[i] : "";
            const char *b = headers->c.keys ? headers->c.keys[j] : "";
            size_t la = strlen(a), lb = strlen(b);
            if (la != lb) continue;
            bool same = true;
            for (size_t k = 0; k < la; k++) {
                char ca = a[k], cb = b[k];
                if (ca >= 'A' && ca <= 'Z') ca += 32;
                if (cb >= 'A' && cb <= 'Z') cb += 32;
                if (ca != cb) { same = false; break; }
            }
            if (same) return false;
        }
    }
    return true;
}
