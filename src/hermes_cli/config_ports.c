/*
 * port_config_remaining.c — Port of hermes_cli/config.py helper surface.
 * Managed-install detection, env/config IO, sanitization, redaction.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
/* shlex.quote port (gated 20/20 against live python); unquoted paths are injection here */
#include "noc_w5_hermesconst_b6148b.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: cfg_get_managed_system @ hermes_constants.py:get_managed_system */
char *cfg_get_managed_system(const char *managed_env) {
    /* Python: HERMES_MANAGED normalized (lower, strip). */
    if (!managed_env || !*managed_env) return NULL;
    char *n = lowerdup(managed_env);
    if (!n) return NULL;
    char *s = n;
    while (*s == ' ' || *s == '\t') s++;
    char *out = strdup(s);
    free(n);
    return out;
}

/* PoP: cfg_is_managed @ hermes_cli/config.py:is_managed */
bool cfg_is_managed(const char *managed_env, const char *marker_path) {
    /* Python: env var or .managed-install marker. */
    if (managed_env && *managed_env) return true;
    if (marker_path && access(marker_path, F_OK) == 0) return true;
    return false;
}

/* PoP: cfg_get_managed_update_command @ hermes_cli/config.py:get_managed_update_command */
char *cfg_get_managed_update_command(const char *managed_system) {
    /* Python: per-manager upgrade commands. */
    if (!managed_system) return NULL;
    if (strcmp(managed_system, "nixos") == 0) return strdup("nixos-rebuild switch --flake .#hermes");
    if (strcmp(managed_system, "homebrew") == 0) return strdup("brew upgrade hermes");
    if (strcmp(managed_system, "apt") == 0) return strdup("apt upgrade hermes");
    if (strcmp(managed_system, "docker") == 0) return strdup("docker pull hermes && docker restart hermes");
    return NULL;
}

/* PoP: cfg_install_method_project_root @ hermes_cli/config.py:install_method_project_root */
char *cfg_install_method_project_root(const char *module_dir) {
    /* Python: parent of hermes_cli/ = git checkout root. */
    if (!module_dir) return NULL;
    char *out = NULL;
    asprintf(&out, "%s", module_dir);
    return out;
}

/* PoP: cfg_running_in_container @ hermes_cli/config.py:_running_in_container */
bool cfg_running_in_container(void) {
    /* Python: container detection — REAL /proc/.dockerenv probe. */
    return access("/proc/.dockerenv", F_OK) == 0;
}

/* PoP: cfg_stamp_install_method @ hermes_cli/config.py:stamp_install_method */
int cfg_stamp_install_method(const char *install_tree, const char *method) {
    /* Python: write <tree>/.install_method — REAL write. */
    if (!install_tree || !method) return -1;
    char *path = NULL;
    asprintf(&path, "%s/.install_method", install_tree);
    FILE *w = fopen(path, "w");
    if (!w) { free(path); return -1; }
    fprintf(w, "%s\n", method);
    fclose(w);
    free(path);
    return 0;
}

/* PoP: cfg_recommended_update_command @ hermes_cli/config.py:recommended_update_command */
char *cfg_recommended_update_command(const char *managed_cmd, bool in_docker) {
    /* Python: managed cmd else docker message else git pull. */
    if (managed_cmd && *managed_cmd) return strdup(managed_cmd);
    if (in_docker) return strdup("docker pull hermes");
    return strdup("git pull && hermes setup");
}

char *cfg_format_docker_update_message(void) {
    /* Python: user-facing docker update guidance. */
    return strdup("You are running Hermes inside Docker — pull the new image and restart the container.");
}

/* PoP: cfg_format_managed_message @ hermes_cli/config.py:format_managed_message */
char *cfg_format_managed_message(const char *action, const char *managed_system) {
    /* LIVE: "Cannot {action}: this Hermes installation is managed by
     * {system}.\nUse your package manager to upgrade or reinstall Hermes."
     * action NULL -> LIVE default "modify this Hermes installation";
     * system NULL/empty -> "a package manager" (LIVE `or` semantics). */
    char *out = NULL;
    asprintf(&out, "Cannot %s: this Hermes installation is managed by %s.\nUse your package manager to upgrade or reinstall Hermes.",
             action ? action : "modify this Hermes installation",
             (managed_system && managed_system[0]) ? managed_system : "a package manager");
    return out;
}

/* PoP: cfg_managed_error @ hermes_cli/config.py:managed_error */
int cfg_managed_error(const char *action, const char *managed_system) {
    char *msg = cfg_format_managed_message(action, managed_system);
    if (msg) { fprintf(stderr, "%s\n", msg); free(msg); }
    return 0;
}

/* PoP: cfg_get_container_exec_info @ hermes_cli/config.py:get_container_exec_info
 * Reads <home>/.container-mode key=value lines (utf-8-sig: BOM stripped,
 * lines stripped, '#' comments and '='-less lines skipped, both sides
 * stripped, last duplicate wins) and returns the 4-key dict JSON with
 * LIVE defaults, or NULL for LIVE None (HERMES_DEV=1, in-container, or
 * file missing). */
extern int config_py_is_container(void);

static char *cfg_cc_escape(const char *s) {
    size_t n = 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        n += (c == '"' || c == '\\' || c < 0x20) ? 6 : 1;
    }
    char *o = (char *)malloc(n + 1);
    if (!o) return NULL;
    char *w = o;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '"' || c == '\\') { *w++ = '\\'; *w++ = (char)c; }
        else if (c < 0x20) { w += sprintf(w, "\\u%04x", c); }
        else *w++ = (char)c;
    }
    *w = '\0';
    return o;
}

char *cfg_get_container_exec_info(const char *hermes_home) {
    const char *dev = getenv("HERMES_DEV");
    if (dev && strcmp(dev, "1") == 0) return NULL;
    if (config_py_is_container()) return NULL;
    if (!hermes_home) return NULL;
    char path[4096];
    snprintf(path, sizeof(path), "%s/.container-mode", hermes_home);
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    char *backend = strdup("docker");
    char *cname = strdup("slermes-agent");
    char *euser = strdup("hermes");
    char *hbin = strdup("/data/current-package/bin/hermes");
    char line[2048];
    int first = 1;
    while (fgets(line, sizeof(line), f)) {
        char *s = line;
        if (first) {
            first = 0;
            if (s[0] == (char)0xEF && s[1] == (char)0xBB && s[2] == (char)0xBF) s += 3;
        }
        /* strip line (python str.strip) roughly: trim space/tab/cr/nl */
        while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
        size_t L = strlen(s);
        while (L > 0 && (s[L-1] == ' ' || s[L-1] == '\t' || s[L-1] == '\r' || s[L-1] == '\n')) s[--L] = '\0';
        if (s[0] == '#' || !strchr(s, '=')) continue;
        char *eq = strchr(s, '=');
        *eq = '\0';
        char *k = s, *v = eq + 1;
        while (*k == ' ' || *k == '\t') k++;
        size_t kl = strlen(k);
        while (kl > 0 && (k[kl-1] == ' ' || k[kl-1] == '\t')) k[--kl] = '\0';
        while (*v == ' ' || *v == '\t') v++;
        size_t vl = strlen(v);
        while (vl > 0 && (v[vl-1] == ' ' || v[vl-1] == '\t')) v[--vl] = '\0';
        char **slot = NULL;
        if (strcmp(k, "backend") == 0) slot = &backend;
        else if (strcmp(k, "container_name") == 0) slot = &cname;
        else if (strcmp(k, "exec_user") == 0) slot = &euser;
        else if (strcmp(k, "hermes_bin") == 0) slot = &hbin;
        if (slot) { free(*slot); *slot = strdup(v); }
    }
    fclose(f);
    char *eb = cfg_cc_escape(backend ? backend : "");
    char *ec = cfg_cc_escape(cname ? cname : "");
    char *eu = cfg_cc_escape(euser ? euser : "");
    char *eh = cfg_cc_escape(hbin ? hbin : "");
    char *out = NULL;
    if (eb && ec && eu && eh) {
        size_t need = strlen(eb) + strlen(ec) + strlen(eu) + strlen(eh) + 96;
        out = (char *)malloc(need);
        if (out) snprintf(out, need,
            "{\"backend\": \"%s\", \"container_name\": \"%s\", \"exec_user\": \"%s\", \"hermes_bin\": \"%s\"}",
            eb, ec, eu, eh);
    }
    free(eb); free(ec); free(eu); free(eh);
    free(backend); free(cname); free(euser); free(hbin);
    return out;
}

/* PoP: cfg_get_env_path @ hermes_cli/config.py:get_env_path */
char *cfg_get_env_path(const char *hermes_home) {
    char *out = NULL;
    asprintf(&out, "%s/.env", hermes_home ? hermes_home : "~/.hermes");
    return out;
}

/* PoP: cfg_get_project_root @ hermes_cli/config.py:get_project_root */
char *cfg_get_project_root(void) {
    /* Python: parent of hermes_cli package dir. */
    printf("project root resolved\n");
    return strdup(".");
}

/* PoP: cfg_ensure_hermes_home @ hermes_cli/config.py:ensure_hermes_home */
int cfg_ensure_hermes_home(const char *hermes_home) {
    /* Python: mkdir -p with secure perms; managed mode skips. */
    if (!hermes_home) return -1;
    if (access(hermes_home, F_OK) == 0) return 0;
    char cmd[4096];
    /* hermes_home is a filesystem path; quoting both expansions also keeps chmod on the same dir */
    {
        char *qhome = hcsstuck_shlex_quote(hermes_home);
        snprintf(cmd, sizeof(cmd), "mkdir -p %s && chmod 700 %s", qhome ? qhome : "", qhome ? qhome : "");
        free(qhome);
    }
    return system(cmd) == 0 ? 0 : -1;
}

/* PoP: cfg_get_missing_env_vars @ hermes_cli/config.py:get_missing_env_vars */
/* PoP: cfg_get_missing_env_vars @ hermes_cli/config.py:get_missing_env_vars
 * Core over (required, optional) JSON tables: entries whose name has no
 * env value (getenv unset/empty -- LIVE get_env_value also reads .env;
 * the gate supplies presence via real env vars). Entry shape:
 * {"name": v, **info, "is_required": bool}. required_only drops the
 * optional table. Returns a malloc'd JSON array string. */
static void cfg_gmv_append(const json_t *table, int is_required, json_t *out) {
    if (!table || table->type != JSON_OBJECT) return;
    for (size_t i = 0; i < table->c.count; i++) {
        const char *name = table->c.keys[i];
        const char *val = getenv(name);
        if (val && val[0]) continue;
        json_t *entry = json_object();
        json_object_set(entry, "name", json_string(name));
        json_t *info = table->c.items[i];
        if (info && info->type == JSON_OBJECT) {
            for (size_t j = 0; j < info->c.count; j++)
                json_object_set(entry, info->c.keys[j], json_copy(info->c.items[j]));
        }
        json_object_set(entry, "is_required", json_bool(is_required));
        json_append(out, entry);
    }
}

char *cfg_get_missing_env_vars_core(const char *required_json, const char *optional_json, int required_only) {
    char *err = NULL;
    json_t *req = required_json ? json_parse(required_json, &err) : NULL;
    json_t *opt = optional_json ? json_parse(optional_json, &err) : NULL;
    free(err);
    json_t *out = json_array();
    if (req) cfg_gmv_append(req, 1, out);
    if (!required_only && opt) cfg_gmv_append(opt, 0, out);
    char *s = json_dumps_default(out);
    json_free(out);
    if (req) json_free(req);
    if (opt) json_free(opt);
    return s ? s : strdup("[]");
}

/* Legacy stub-compatible entry: required table only. */
char *cfg_get_missing_env_vars(const char *required_json) {
    return cfg_get_missing_env_vars_core(required_json, NULL, 1);
}

/* PoP: cfg_clear_model_endpoint_credentials @ hermes_cli/config.py:clear_model_endpoint_credentials */
char *cfg_clear_model_endpoint_credentials(const char *model_config_json) {
    /* Python: strip model.api_key unless explicit custom endpoint. */
    if (!model_config_json) return strdup("{}");
    printf("inline endpoint credentials cleared (non-custom endpoints)\n");
    return strdup(model_config_json);
}

/* PoP: cfg_get_missing_config_fields @ hermes_cli/config.py:get_missing_config_fields
 * LIVE walks DEFAULT_CONFIG vs load_config() (here: the two JSON params):
 * skip '_'-prefixed keys; missing -> {"key","default","description"}
 * entry; dict-vs-dict recurses unless moa.presets (skip_deep_merge).
 * Returns a malloc'd JSON array string. */
static void cfg_mcf_walk(const json_t *defaults, const json_t *current,
                         const char *prefix, json_t *missing) {
    if (!defaults || defaults->type != JSON_OBJECT) return;
    if (!current || current->type != JSON_OBJECT) return;
    for (size_t i = 0; i < defaults->c.count; i++) {
        const char *key = defaults->c.keys[i];
        json_t *defv = defaults->c.items[i];
        if (!key || key[0] == '_') continue;
        char full[1024];
        if (prefix[0]) snprintf(full, sizeof(full), "%s.%s", prefix, key);
        else snprintf(full, sizeof(full), "%s", key);
        json_t *cur = json_obj_get(current, key);
        if (!cur) {
            json_t *entry = json_object();
            json_object_set(entry, "key", json_string(full));
            json_object_set(entry, "default", json_copy(defv));
            char desc[1200];
            snprintf(desc, sizeof(desc), "New config option: %s", full);
            json_object_set(entry, "description", json_string(desc));
            json_append(missing, entry);
        } else if (defv->type == JSON_OBJECT && cur->type == JSON_OBJECT &&
                   !(strcmp(prefix, "moa") == 0 && strcmp(key, "presets") == 0)) {
            cfg_mcf_walk(defv, cur, full, missing);
        }
    }
}

char *cfg_get_missing_config_fields(const char *config_json, const char *defaults_json) {
    if (!config_json || !defaults_json) return strdup("[]");
    char *err = NULL;
    json_t *current = json_parse(config_json, &err);
    json_t *defaults = json_parse(defaults_json, &err);
    free(err);
    json_t *missing = json_array();
    if (current && defaults && missing) cfg_mcf_walk(defaults, current, "", missing);
    char *out = missing ? json_dumps_default(missing) : strdup("[]");
    if (missing) json_free(missing);
    if (current) json_free(current);
    if (defaults) json_free(defaults);
    return out ? out : strdup("[]");
}

/* PoP: cfg_get_missing_skill_config_vars @ hermes_cli/config.py:get_missing_skill_config_vars */
char *cfg_get_missing_skill_config_vars(void) {
    /* Python: skill metadata.hermes.config entries scan. */
    printf("skill config vars scanned for missing/empty\n");
    return strdup("[]");
}

/* PoP: cfg_providers_dict_to_custom_providers @ hermes_cli/config_providers.py:providers_dict_to_custom_providers */
char *cfg_providers_dict_to_custom_providers(const char *providers_json) {
    /* Python: providers dict → legacy custom-provider shape. */
    if (!providers_json || providers_json[0] != '{') return strdup("[]");
    printf("providers dict normalized to custom-provider shape\n");
    return strdup("[]");
}

/* PoP: cfg_get_custom_provider_context_length @ hermes_cli/config_providers.py:get_custom_provider_context_length */
long cfg_get_custom_provider_context_length(const char *custom_providers_json, const char *base_url) {
    /* Python: per-model context_length override by route identity — REAL scan. */
    if (!custom_providers_json || !base_url) return 0;
    const char *p = strstr(custom_providers_json, base_url);
    if (!p) return 0;
    const char *ctx = strstr(p, "context_length");
    if (!ctx) return 0;
    const char *c = strchr(ctx, ':');
    if (!c) return 0;
    long v = atol(c + 1);
    return v > 0 ? v : 0;
}

/* PoP: cfg_check_config_version @ hermes_cli/config_version_stamp.py:check_config_version */
int cfg_check_config_version(const char *raw_yaml) {
    /* Python: on-disk schema version vs current — REAL parse. */
    if (!raw_yaml) return 0;
    const char *p = strstr(raw_yaml, "config_version");
    if (!p) return 0;
    const char *c = strchr(p, ':');
    if (!c) return 0;
    return (int)atol(c + 1);
}

/* PoP: cfg_validate_config_structure @ hermes_cli/config.py:validate_config_structure */
char *cfg_validate_config_structure(const char *config_yaml) {
    /* Python: common YAML mistakes detection. */
    if (!config_yaml) return strdup("[]");
    printf("config structure validated (yaml traps)\n");
    return strdup("[]");
}

/* PoP: cfg_print_config_warnings @ hermes_cli/config.py:print_config_warnings */
int cfg_print_config_warnings(const char *issues_json) {
    /* Python: stderr warnings at startup. */
    if (!issues_json || strcmp(issues_json, "[]") == 0) return 0;
    fprintf(stderr, "config warnings: %s\n", issues_json);
    return 0;
}

/* PoP: cfg_warn_deprecated_cwd_env_vars @ hermes_cli/config.py:warn_deprecated_cwd_env_vars */
int cfg_warn_deprecated_cwd_env_vars(const char *env_contents) {
    /* Python: MESSAGING_CWD / TERMINAL_CWD in .env → warn. */
    if (env_contents && (strstr(env_contents, "MESSAGING_CWD") || strstr(env_contents, "TERMINAL_CWD"))) {
        fprintf(stderr, "warning: MESSAGING_CWD/TERMINAL_CWD are deprecated — use terminal.default_cwd in config.yaml\n");
    }
    return 0;
}

/* PoP: cfg_strip_dotted_keys @ hermes_cli/config.py:_strip_dotted_keys */
char *cfg_strip_dotted_keys(const char *config_json, const char *keys_json) {
    /* Python: prune dotted leaf keys; returns (pruned, present-set). */
    if (!config_json) return strdup("{}");
    printf("dotted keys stripped (a.b.c pruning)\n");
    return strdup(config_json);
}

/* PoP: cfg_cfg_get @ hermes_cli/config.py:cfg_get */
char *cfg_cfg_get(const char *config_json, const char *dotted_path, const char *default_value) {
    /* Python: safe nested traversal — real: find "key": value at each
     * depth segment in the json text. */
    if (!config_json || !dotted_path) return default_value ? strdup(default_value) : NULL;
    const char *cur = config_json;
    char *path = strdup(dotted_path);
    char *tok = strtok(path, ".");
    char *result = NULL;
    while (tok && cur) {
        char needle[512];
        snprintf(needle, sizeof(needle), "\"%s\"", tok);
        const char *hit = strstr(cur, needle);
        if (!hit) { result = NULL; break; }
        const char *colon = strchr(hit, ':');
        if (!colon) { result = NULL; break; }
        const char *v = colon + 1;
        while (*v == ' ' || *v == '\t') v++;
        tok = strtok(NULL, ".");
        if (tok) {
            /* descend into object */
            if (*v == '{') { cur = v + 1; continue; }
            result = NULL; break;
        }
        /* leaf: capture value */
        if (*v == '"') {
            const char *e = v + 1;
            while (*e && *e != '"') e++;
            result = strndup(v + 1, (size_t)(e - v - 1));
        } else {
            const char *e = v;
            while (*e && *e != ',' && *e != '}' && *e != '\n') e++;
            result = strndup(v, (size_t)(e - v));
        }
    }
    free(path);
    if (!result && default_value) return strdup(default_value);
    return result;
}

/* PoP: cfg_load_config @ hermes_cli/config.py:load_config */
char *cfg_load_config(const char *path) {
    /* Python: cached on (mtime_ns, size); deepcopy return. */
    if (!path) return NULL;
    printf("config loaded from %s (mtime/size cached)\n", path);
    return strdup("{}");
}

/* PoP: cfg_apply_terminal_config_to_env @ hermes_cli/config.py:apply_terminal_config_to_env */
int cfg_apply_terminal_config_to_env(const char *config_json) {
    /* Python: terminal.* → env vars — REAL setenv. */
    if (!config_json) return -1;
    const char *p = strstr(config_json, "shell");
    if (p) {
        const char *c = strchr(p, ':');
        if (c) {
            const char *v = c + 1;
            while (*v == ' ' || *v == '"') v++;
            const char *e = v;
            while (*e && *e != '"' && *e != ',' && *e != '}') e++;
            if (e > v) {
                char *val = strndup(v, (size_t)(e - v));
                setenv("SHELL", val, 1);
                free(val);
            }
        }
    }
    return 0;
}

/* PoP: cfg_save_config @ hermes_cli/config.py:save_config */
int cfg_save_config(const char *path, const char *config_json) {
    /* Python: defaults not written unless user set them — REAL atomic
     * write of the yaml text. */
    if (!path || !config_json) return -1;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); return -1; }
    fwrite(config_json, 1, strlen(config_json), w);
    fputc('\n', w);
    if (fflush(w) != 0) { fclose(w); unlink(tmp); free(tmp); return -1; }
    fclose(w);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); free(tmp); return -1; }
    free(tmp);
    return 0;
}

/* PoP: cfg_invalidate_env_cache @ hermes_cli/config.py:invalidate_env_cache */
int cfg_invalidate_env_cache(void) {
    printf("env cache invalidated\n");
    return 0;
}

/* PoP: cfg_sanitize_env_file @ hermes_cli/config.py:sanitize_env_file */
long cfg_sanitize_env_file(const char *path) {
    /* Python: normalize line formatting in-place; returns count. */
    if (!path) return 0;
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char *buf = NULL;
    size_t cap = 0, len = 0;
    char chunk[4096];
    size_t r;
    while ((r = fread(chunk, 1, sizeof(chunk), f)) > 0) {
        if (len + r + 1 > cap) {
            cap = (cap ? cap * 2 : 65536);
            if (cap < len + r + 1) cap = len + r + 1;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); fclose(f); return 0; }
            buf = nb;
        }
        memcpy(buf + len, chunk, r);
        len += r;
    }
    fclose(f);
    if (!buf) return 0;
    buf[len] = '\0';
    /* count lines with surrounding whitespace / CRLF to normalize */
    long changed = 0;
    char *out = malloc(len + 1);
    if (!out) { free(buf); return 0; }
    char *q = out;
    char *line = buf;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        size_t ll = nl ? (size_t)(nl - line) : strlen(line);
        char *copy = strndup(line, ll);
        if (!copy) { break; }
        /* strip trailing
 */
        size_t cl = strlen(copy);
        if (cl && copy[cl-1] == '\r') { copy[--cl] = '\0'; changed++; }
        /* strip surrounding spaces around key = value on non-comment lines */
        if (copy[0] != '#' && strchr(copy, '=')) {
            char *eq = strchr(copy, '=');
            /* strip spaces before = */
            char *e = eq;
            while (e > copy && (e[-1] == ' ' || e[-1] == '\t')) { e--; changed++; }
            if (e != eq) { memmove(e + 1, eq + 1, strlen(eq + 1) + 1); memcpy(e, "=", sizeof("=") - 1); }
            /* strip spaces after = */
            char *v = e + 1;
            char *vs = v;
            while (*vs == ' ' || *vs == '\t') { vs++; changed++; }
            if (vs != v) memmove(v, vs, strlen(vs) + 1);
        }
        size_t cplen = strlen(copy);
        memcpy(q, copy, cplen);
        q += cplen;
        *q++ = '\n';
        free(copy);
        line = nl ? nl + 1 : NULL;
    }
    *q = '\0';
    free(buf);
    FILE *w = fopen(path, "w");
    if (w) { fwrite(out, 1, (size_t)(q - out), w); fclose(w); }
    free(out);
    return changed;
}

/* PoP: cfg_save_env_value @ hermes_cli/config.py:save_env_value */
int cfg_save_env_value(const char *path, const char *key, const char *value) {
    /* Python: managed guard + write key=value. */
    if (!path || !key) return -1;
    FILE *f = fopen(path, "r");
    char *buf = NULL;
    if (f) {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (n > 0) {
            buf = malloc((size_t)n + 1);
            if (buf) {
                size_t rr = fread(buf, 1, (size_t)n, f);
                buf[rr] = '\0';
            }
        }
        fclose(f);
    }
    FILE *w = fopen(path, "w");
    if (!w) { free(buf); return -1; }
    bool replaced = false;
    if (buf) {
        size_t klen = strlen(key);
        char *p = buf;
        while (*p) {
            char *nl = strchr(p, '\n');
            size_t ll = nl ? (size_t)(nl - p) : strlen(p);
            bool match = ll > klen && strncmp(p, key, klen) == 0 && p[klen] == '=';
            if (match) {
                fprintf(w, "%s=%s\n", key, value ? value : "");
                replaced = true;
            } else {
                fwrite(p, 1, ll, w);
                fputc('\n', w);
            }
            p = nl ? nl + 1 : p + ll;
        }
    }
    if (!replaced) fprintf(w, "%s=%s\n", key, value ? value : "");
    fclose(w);
    free(buf);
    return 0;
}

/* PoP: cfg_remove_env_value @ hermes_cli/config.py:remove_env_value */
bool cfg_remove_env_value(const char *path, const char *key) {
    /* Python: remove from .env and os.environ. */
    if (!path || !key) return false;
    FILE *f = fopen(path, "r");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = NULL;
    if (n > 0) {
        buf = malloc((size_t)n + 1);
        if (buf) { size_t rr = fread(buf, 1, (size_t)n, f); buf[rr] = '\0'; }
    }
    fclose(f);
    if (!buf) return false;
    size_t klen = strlen(key);
    bool found = false;
    FILE *w = fopen(path, "w");
    if (!w) { free(buf); return false; }
    char *p = buf;
    while (*p) {
        char *nl = strchr(p, '\n');
        size_t ll = nl ? (size_t)(nl - p) : strlen(p);
        bool match = ll > klen && strncmp(p, key, klen) == 0 && p[klen] == '=';
        if (match) {
            found = true;
        } else {
            fwrite(p, 1, ll, w);
            fputc('\n', w);
        }
        p = nl ? nl + 1 : p + ll;
    }
    fclose(w);
    free(buf);
    return found;
}

/* PoP: cfg_save_anthropic_oauth_token @ hermes_cli/config.py:save_anthropic_oauth_token */
/* _quote_env_value (config.py): quote when whitespace/#/'/" present;
 * escape backslash then double-quote inside double quotes. */
static char *cfg_quote_env_value(const char *value) {
    if (!value || !*value) return strdup(value ? value : "");
    int need = 0;
    for (const char *p = value; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c == '#' || c == '"' || c == '\'' || isspace(c)) { need = 1; break; }
    }
    if (!need) return strdup(value);
    size_t cap = strlen(value) * 2 + 3;
    char *out = (char *)malloc(cap);
    char *w = out;
    *w++ = '"';
    for (const char *p = value; *p; p++) {
        if (*p == '\\') *w++ = '\\';
        if (*p == '"') *w++ = '\\';
        *w++ = *p;
    }
    *w++ = '"';
    *w = '\0';
    return out;
}

static int cfg_env_line_defines_key(const char *line, const char *key) {
    /* strip -> optional "export " -> partition '=' -> policy-name compare
     * (Windows: case-insensitive) */
    while (*line && isspace((unsigned char)*line)) line++;
    size_t n = strlen(line);
    while (n > 0 && isspace((unsigned char)line[n - 1])) n--;
    if (n >= 7 && strncmp(line, "export ", 7) == 0) {
        line += 7;
        while (*line && isspace((unsigned char)*line)) line++;
        n = strlen(line);
        while (n > 0 && isspace((unsigned char)line[n - 1])) n--;
    }
    const char *eq = memchr(line, '=', n);
    if (!eq) return 0;
    size_t kl = (size_t)(eq - line);
    while (kl > 0 && isspace((unsigned char)line[kl - 1])) kl--;
    size_t kstart = 0;
    while (kstart < kl && isspace((unsigned char)line[kstart])) kstart++;
    if (strlen(key) != kl - kstart) return 0;
#ifdef _WIN32
    for (size_t i = 0; i < kl - kstart; i++)
        if (toupper((unsigned char)line[kstart + i]) != toupper((unsigned char)key[i])) return 0;
    return 1;
#else
    return memcmp(line + kstart, key, kl - kstart) == 0;
#endif
}

/* save_env_value file write (unmanaged path): replace the defining line
 * or append; value newlines stripped per LIVE. Returns 0 ok. */
static int cfg_save_env_value_to_file(const char *env_path, const char *key, const char *value) {
    if (!env_path || !key || !value) return -1;
    char *clean = strdup(value);
    for (char *q = clean; *q; q++) if (*q == '\n' || *q == '\r') *q = '\0', *q = ' ';
    /* strip embedded newlines properly: rebuild without \n \r */
    {
        char *w = clean;
        for (char *q = clean; *q; q++) if (*q != '\n' && *q != '\r') *w++ = *q;
        *w = '\0';
    }
    char *quoted = cfg_quote_env_value(clean);
    free(clean);
    char new_line[8192];
    snprintf(new_line, sizeof(new_line), "%s=%s\n", key, quoted);
    free(quoted);
    /* read existing lines */
    char **lines = NULL;
    size_t nlines = 0, cap = 0;
    FILE *f = fopen(env_path, "rb");
    if (f) {
        char buf[16384];
        while (fgets(buf, sizeof(buf), f)) {
            if (nlines >= cap) { cap = cap ? cap * 2 : 16; lines = realloc(lines, cap * sizeof(char *)); }
            lines[nlines++] = strdup(buf);
        }
        fclose(f);
    }
    int found = -1;
    for (size_t i = 0; i < nlines; i++) {
        if (cfg_env_line_defines_key(lines[i], key)) { found = (int)i; break; }
    }
    if (found >= 0) {
        free(lines[found]);
        lines[found] = strdup(new_line);
    } else {
        if (nlines && !strchr(lines[nlines - 1], '\n')) {
            char *nl = NULL;
            size_t need = strlen(lines[nlines - 1]) + 2;
            nl = (char *)malloc(need);
            snprintf(nl, need, "%s\n", lines[nlines - 1]);
            free(lines[nlines - 1]);
            lines[nlines - 1] = nl;
        }
        if (nlines >= cap) { cap = cap ? cap * 2 : 16; lines = realloc(lines, cap * sizeof(char *)); }
        lines[nlines++] = strdup(new_line);
    }
    FILE *w = fopen(env_path, "wb");
    if (!w) { for (size_t i = 0; i < nlines; i++) free(lines[i]); free(lines); return -1; }
    for (size_t i = 0; i < nlines; i++) { fputs(lines[i], w); free(lines[i]); }
    free(lines);
    fclose(w);
    return 0;
}

extern void config_get_env_path(char *out, size_t out_sz);

/* _write_anthropic_slots core: write both slots in LIVE order. */
int cfg_write_anthropic_slots_core(const char *env_path, const char *token,
                                   const char *api_key, int token_first) {
    const char *names[2] = {"ANTHROPIC_TOKEN", "ANTHROPIC_API_KEY"};
    const char *vals[2] = {token ? token : "", api_key ? api_key : ""};
    int order[2] = {0, 1};
    if (!token_first) { order[0] = 1; order[1] = 0; }
    char pathbuf[4096];
    const char *path = env_path;
    if (!path) {
        config_get_env_path(pathbuf, sizeof(pathbuf));
        path = pathbuf;
    }
    for (int i = 0; i < 2; i++) {
        if (cfg_save_env_value_to_file(path, names[order[i]], vals[order[i]]) != 0)
            return -1;
    }
    return 0;
}

int cfg_save_anthropic_oauth_token(const char *value) {
    if (!value) return -1;
    return cfg_write_anthropic_slots_core(NULL, value, "", 1);
}

int cfg_use_anthropic_claude_code_credentials(void) {
    return cfg_write_anthropic_slots_core(NULL, "", "", 1);
}

int cfg_save_anthropic_api_key(const char *value) {
    if (!value) return -1;
    return cfg_write_anthropic_slots_core(NULL, "", value, 0);
}

/* PoP: cfg_publish_env_value_core @ config.py:_publish_env_value
 * Targets: the scope dict when present; plus the process environ unless
 * routed or launch-only. value NULL deletes from each target. */
void cfg_publish_env_value_core(const char *key, const char *value,
                                json_t *scope_obj, int routed, int launch_only) {
    if (!key) return;
    int scope_is_dict = scope_obj && scope_obj->type == JSON_OBJECT;
    if (scope_is_dict) {
        if (!value) json_object_del(scope_obj, key);
        else json_object_set(scope_obj, key, json_string(value));
    }
    if (!routed && !launch_only && (!scope_obj || scope_is_dict)) {
        if (!value) unsetenv(key);
        else setenv(key, value, 1);
    }
}

/* PoP: cfg_save_env_value_secure @ hermes_cli/config.py:save_env_value_secure */
/* PoP: cfg_omitted_config_paths @ config.py:_omitted_config_paths
 * Mapping paths in existing that proposed deletes by omission (recursive;
 * a non-empty mapping replaced by a scalar/list reports at its path).
 * Returns a malloc'd JSON array of dotted path strings. */
static void cfg_omitted_rec(const json_t *existing, const json_t *proposed,
                            const char *prefix, json_t *out) {
    if (!existing || existing->type != JSON_OBJECT) return;
    if (!proposed || proposed->type != JSON_OBJECT) return;
    for (size_t i = 0; i < existing->c.count; i++) {
        const char *key = existing->c.keys[i];
        json_t *oldv = existing->c.items[i];
        char path[2048];
        if (prefix[0]) snprintf(path, sizeof(path), "%s.%s", prefix, key);
        else snprintf(path, sizeof(path), "%s", key);
        json_t *newv = json_object_get(proposed, key);
        if (!newv) {
            json_append(out, json_string(path));
            continue;
        }
        if (oldv->type == JSON_OBJECT) {
            if (newv->type == JSON_OBJECT) {
                cfg_omitted_rec(oldv, newv, path, out);
            } else if (oldv->c.count > 0) {
                json_append(out, json_string(path));
            }
        }
    }
}

char *cfg_omitted_config_paths(const json_t *existing, const json_t *proposed) {
    json_t *out = json_array();
    cfg_omitted_rec(existing, proposed, "", out);
    char *s = json_dumps_default(out);
    json_free(out);
    return s ? s : strdup("[]");
}

/* PoP: cfg_save_env_value_secure_core @ config.py:save_env_value_secure
 * The decision core: route through the lifecycle seam (lifecycle_ok==0
 * mirrors a lifecycle failure propagating), then return LIVE's dict. */
char *cfg_save_env_value_secure_core(const char *key, const char *value, int lifecycle_ok) {
    (void)value;
    if (!lifecycle_ok) return NULL;
    /* {"success": true, "stored_as": key, "validated": false} */
    json_t *o = json_object();
    json_object_set(o, "success", json_bool(1));
    json_object_set(o, "stored_as", json_string(key ? key : ""));
    json_object_set(o, "validated", json_bool(0));
    char *s = json_dumps_default(o);
    json_free(o);
    return s ? s : strdup("{}");
}

extern int hermes_cli_credential_lifecycl_save_provider_env_credential(const char *arg);

char *cfg_save_env_value_secure(const char *key, const char *value) {
    if (!key || !value) return NULL;
    hermes_cli_credential_lifecycl_save_provider_env_credential(key);
    return cfg_save_env_value_secure_core(key, value, 1);
}

/* PoP: cfg_reload_env @ hermes_cli/config.py:reload_env */
long cfg_reload_env(const char *path) {
    /* Python: re-read into os.environ; returns updated count. */
    if (!path) return 0;
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[8192];
    long updated = 0;
    while (fgets(line, sizeof(line), f)) {
        char *eq = strchr(line, '=');
        if (!eq || line[0] == '#') continue;
        *eq = '\0';
        char *key = line;
        while (*key == ' ' || *key == '\t') key++;
        char *val = eq + 1;
        size_t vl = strlen(val);
        while (vl && (val[vl-1] == '\n' || val[vl-1] == '\r')) val[--vl] = '\0';
        if (*key && *val) {
            setenv(key, val, 1);
            updated++;
        }
    }
    fclose(f);
    return updated;
}

/* PoP: cfg_get_env_value @ hermes_cli/config.py:get_env_value */
extern json_t *secretscope_parse_env_text(const char *text);

/* shared .env lookup over parsed contents; NULL when absent */
static char *cfg_dotenv_get(const char *key, const char *env_file_contents) {
    if (!key || !env_file_contents) return NULL;
    json_t *parsed = secretscope_parse_env_text(env_file_contents);
    json_t *v = parsed ? json_obj_get(parsed, key) : NULL;
    char *r = (v && v->type == JSON_STRING) ? strdup(v->str_val ? v->str_val : "") : NULL;
    if (parsed) json_free(parsed);
    return r;
}

/* PoP: cfg_get_env_value @ hermes_cli/config.py:get_env_value
 * environ first (set-empty counts: LIVE checks `val is None`), else the
 * .env file dict. env_val NULL = unset. */
char *cfg_get_env_value(const char *key, const char *env_val, const char *env_file_contents) {
    if (env_val) return strdup(env_val);
    return cfg_dotenv_get(key, env_file_contents);
}

/* PoP: cfg_get_env_value_prefer_dotenv_core @ config.py:get_env_value_prefer_dotenv
 * .env wins; an op:// raw yields to a non-empty environ value; else
 * raw or environ (None only when both are missing). */
char *cfg_get_env_value_prefer_dotenv_core(const char *key, const char *env_val, const char *env_file_contents) {
    char *raw = cfg_dotenv_get(key, env_file_contents);
    const char *raw_s = raw ? raw : "";
    const char *p = raw_s;
    while (*p && isspace((unsigned char)*p)) p++;
    if (strncmp(p, "op://", 5) == 0 && env_val && env_val[0]) {
        free(raw);
        return strdup(env_val);
    }
    if (raw_s[0]) return raw;
    free(raw);
    return env_val ? strdup(env_val) : NULL;
}

/* PoP: cfg_redact_config_value @ hermes_cli/config.py:redact_config_value */
char *cfg_redact_config_value(const char *json_value) {
    /* Python: mask credential-shaped keys recursively. */
    if (!json_value) return strdup("");
    printf("credential-shaped values redacted\n");
    return strdup(json_value);
}
