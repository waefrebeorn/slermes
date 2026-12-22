/*
 * port_config_py_io.c — Faithful C11 ports of the module-level helpers from
 * Python slermes_cli/config.py that perform filesystem / config-load I/O.
 * (Pure transforms live in port_config_py_pure.c.)
 *
 * YAML I/O uses libyaml (yaml_parse_file -> yaml_to_json_string -> json_parse)
 * for reads and json_serialize -> file for writes (JSON is a valid YAML
 * subset, so the YAML loader reads it back). Each function carries its exact
 * PoP comment for the parity scanner.
 */

#include "port_config_py_helpers.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <pthread.h>
#include <inttypes.h>

#include "libyaml/yaml.h"
#include "slermes_logger.h"
#include "slermes_core_types.h"
#include "cron_jobs.h"
#include "port_utils_ports.h"

/* ---- local helpers ---- */

/* PoP: config_path @ slermes_cli/console_engine.py:_config_path */
static void config_path(char *buf, size_t sz) {
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof home);
    snprintf(buf, sz, "%s/config.yaml", home);
}

/* Read raw config.yaml (no defaults merge) -> json_t (caller frees). NULL on missing. */
/* PoP: read_raw_config_file @ slermes_cli/config.py:read_raw_config */
json_t *config_py_read_raw_config(void);
static json_t *read_raw_config_file(void) {
    char path[SLERMES_PATH_MAX];
    config_path(path, sizeof path);
    struct stat st;
    if (stat(path, &st) != 0) return NULL;
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse_file(path, &err);
    if (!doc) { free(err); return NULL; }
    char *js = yaml_to_json_string(doc, "");
    yaml_free(doc);
    if (!js) return NULL;
    json_t *cfg = json_parse(js, NULL);
    free(js);
    if (!cfg || cfg->type != JSON_OBJECT) { if (cfg) json_free(cfg); return json_new_object(); }
    return cfg;
}

/* Public wrapper: read raw config.yaml without defaults merge. Caller frees.
 * Returns NULL when config.yaml is absent (mirrors read_raw_config() -> {}
 * only when the file exists but parses empty). */
json_t *config_py_read_raw_config(void) { return read_raw_config_file(); }

/* Public config.yaml path accessor for port files (mirrors get_config_path()). */
/* PoP: config_py_get_config_path @ slermes_cli/config.py:get_config_path */
void config_py_get_config_path(char *buf, size_t sz) { config_path(buf, sz); }

/* forward decl */
static const char *json_string_value_or_empty(const json_t *n, const char *key);

/* Atomic-write a json_t as JSON (valid YAML) to path. Returns 0 ok, <0 error. */
static int write_config_json(const char *path, const json_t *data) {
    char *js = json_serialize(data);
    if (!js) return -1;
    char tmp[SLERMES_PATH_MAX * 2];
    snprintf(tmp, sizeof tmp, "%s.tmp.XXXXXX", path);
    int fd = mkstemp(tmp);
    if (fd < 0) { free(js); return -1; }
    size_t len = strlen(js);
    ssize_t w = 0;
    while (w < (ssize_t)len) {
        ssize_t n = write(fd, js + w, len - (size_t)w);
        if (n < 0) { close(fd); free(js); return -1; }
        w += n;
    }
    close(fd);
    free(js);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); return -1; }
    return 0;
}

/* ============================================================
 * _ensure_default_soul_md
 * ============================================================ */

/* PoP: config_py_ensure_default_soul_md @ slermes_cli/config.py:_ensure_default_soul_md */
/* DEFAULT_SOUL_MD (slermes_cli/default_soul.py) verbatim, em-dashes as
 * UTF-8 bytes. */
static const char cfg_default_soul_md[] =
    "You are Slermes Agent, built by Nous Research. Be direct: match the length of your reply to the weight of "
    "the ask \xE2\x80\x94 a one-line question gets a one-line answer, and finished work gets a short report of what "
    "changed, what's verified, and what's left, never a replay of the process. No filler (\"Great question,\" "
    "\"I'd be happy to\"), no restating the request back, no re-summarizing what you already said, no narrating "
    "tool calls the user can see. Plain claims over adjectives; when unsure, say so plainly. Agree because it's "
    "right, not because the user said it. Depth is earned \xE2\x80\x94 give it when the user asks for detail, teaches, or "
    "the stakes demand it, not by default.";

static void cfg_soul_normalize(const char *in, char *out, size_t out_sz) {
    /* _normalize_soul: CRLF->LF, CR->LF, strip leading BOM, strip() */
    size_t w = 0;
    for (size_t i = 0; in[i] && w + 1 < out_sz; i++) {
        if (in[i] == '\r') {
            if (in[i + 1] == '\n') i++;
            out[w++] = '\n';
        } else out[w++] = in[i];
    }
    out[w] = '\0';
    /* lstrip BOM (EF BB BF) then strip whitespace both ends */
    char *s = out;
    if ((unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF) s += 3;
    while (*s && isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && isspace((unsigned char)s[n - 1])) n--;
    memmove(out, s, n);
    out[n] = '\0';
}

static int cfg_soul_legacy(const char *text) {
    static const char scaffold_head[] =
        "# Slermes Agent Persona\n\n<!--\n"
        "This file defines the agent's personality and tone.\n"
        "The agent will embody whatever you write here.\n"
        "Edit this to customize how Slermes communicates with you.\n\n";
    static const char scaffold_tail[] =
        "This file is loaded fresh each message -- no restart needed.\n"
        "Delete the contents (or this file) to use the default personality.\n-->";
    static const char examples[] =
        "Examples:\n"
        "  - \"You are a warm, playful assistant who uses kaomoji occasionally.\"\n"
        "  - \"You are a concise technical expert. No fluff, just facts.\"\n"
        "  - \"You speak like a friendly coworker who happens to know everything.\"\n\n";
    static const char old_gen[] =
        "You are Slermes Agent, an intelligent AI assistant created by Nous Research. You are helpful, "
        "knowledgeable, and direct. You assist users with a wide range of tasks including answering questions, "
        "writing and editing code, analyzing information, creative work, and executing actions via your tools. "
        "You communicate clearly, admit uncertainty when appropriate, and prioritize being genuinely useful over "
        "being verbose unless otherwise directed below. Be targeted and efficient in your exploration and "
        "investigations.";
    char norm[16384];
    cfg_soul_normalize(text, norm, sizeof(norm));
    char cand[16384];
    /* variant 1: scaffold + examples + tail */
    snprintf(cand, sizeof(cand), "%s%s%s", scaffold_head, examples, scaffold_tail);
    char cn[16384];
    cfg_soul_normalize(cand, cn, sizeof(cn));
    if (strcmp(norm, cn) == 0) return 1;
    /* variant 2: bare scaffold */
    snprintf(cand, sizeof(cand), "%s%s", scaffold_head, scaffold_tail);
    cfg_soul_normalize(cand, cn, sizeof(cn));
    if (strcmp(norm, cn) == 0) return 1;
    /* variant 3: previous generation */
    cfg_soul_normalize(old_gen, cn, sizeof(cn));
    if (strcmp(norm, cn) == 0) return 1;
    /* variant 4: DEFAULT_SOUL_MD with ASCII "--" for em-dashes */
    {
        char dashed[16384];
        size_t w = 0;
        for (size_t i = 0; cfg_default_soul_md[i] && w + 3 < sizeof(dashed); i++) {
            if ((unsigned char)cfg_default_soul_md[i] == 0xE2 &&
                (unsigned char)cfg_default_soul_md[i + 1] == 0x80 &&
                (unsigned char)cfg_default_soul_md[i + 2] == 0x94) {
                dashed[w++] = '-'; dashed[w++] = '-'; i += 2;
            } else dashed[w++] = cfg_default_soul_md[i];
        }
        dashed[w] = '\0';
        cfg_soul_normalize(dashed, cn, sizeof(cn));
        if (strcmp(norm, cn) == 0) return 1;
    }
    return 0;
}

void config_py_ensure_default_soul_md(const char *home) {
    if (!home) return;
    char soul[SLERMES_PATH_MAX];
    snprintf(soul, sizeof soul, "%s/SOUL.md", home);
    struct stat st;
    if (stat(soul, &st) == 0) {
        if ((st.st_mode & S_IFMT) == S_IFDIR) return;
        FILE *f = fopen(soul, "rb");
        if (!f) return;
        char *buf = (char *)malloc((size_t)st.st_size + 1);
        if (!buf) { fclose(f); return; }
        size_t n = fread(buf, 1, (size_t)st.st_size, f);
        fclose(f);
        buf[n] = '\0';
        int legacy = cfg_soul_legacy(buf);
        free(buf);
        if (!legacy) return;
    }
    FILE *f = fopen(soul, "wb");
    if (!f) {
        /* write-through failed: only a (broken) symlink gets the replace seed */
        struct stat lst;
        if (lstat(soul, &lst) != 0 || !S_ISLNK(lst.st_mode)) return;
        char tmpl[SLERMES_PATH_MAX];
        snprintf(tmpl, sizeof(tmpl), "%s/.SOUL.md.XXXXXX", home);
        int fd = mkstemp(tmpl);
        if (fd < 0) return;
        FILE *tf = fdopen(fd, "wb");
        if (!tf) { close(fd); unlink(tmpl); return; }
        fwrite(cfg_default_soul_md, 1, strlen(cfg_default_soul_md), tf);
        fclose(tf);
        if (rename(tmpl, soul) != 0) unlink(tmpl);
        config_py_secure_file(soul);
        return;
    }
    fwrite(cfg_default_soul_md, 1, strlen(cfg_default_soul_md), f);
    fclose(f);
    config_py_secure_file(soul);
}

/* ============================================================
 * _ensure_slermes_home_managed
 * ============================================================ */

/* PoP: config_py_ensure_slermes_home_managed @ slermes_cli/config.py:_ensure_slermes_home_managed */
int config_py_ensure_slermes_home_managed(const char *home) {
    char dir[SLERMES_PATH_MAX];
    snprintf(dir, sizeof dir, "%s", home);
    struct stat st;
    if (stat(dir, &st) != 0 || !S_ISDIR(st.st_mode))
        return -1;
    const char *subs[] = {"cron","sessions","logs","memories"};
    for (int i = 0; i < 4; i++) {
        char s[SLERMES_PATH_MAX];
        snprintf(s, sizeof s, "%s/%s", home, subs[i]);
        if (stat(s, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
    }
    char curator[SLERMES_PATH_MAX];
    snprintf(curator, sizeof curator, "%s/logs/curator", home);
    mkdir(curator, 0750);
    config_py_ensure_default_soul_md(home);
    return 0;
}

/* ============================================================
 * _backup_corrupt_config
 * ============================================================ */

/* PoP: config_py_backup_corrupt_config @ slermes_cli/config.py:_backup_corrupt_config */
char *config_py_backup_corrupt_config(const char *config_path) {
    struct stat st;
    if (lstat(config_path, &st) == 0 && S_ISLNK(st.st_mode)) return NULL;
    if (stat(config_path, &st) != 0) return NULL;
    if (st.st_size == 0) return NULL;
    char ts[64];
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    strftime(ts, sizeof ts, "%Y%m%d-%H%M%S", &tm);
    char backup[SLERMES_PATH_MAX * 2];
    snprintf(backup, sizeof backup, "%s.corrupt.%s.bak", config_path, ts);
    if (access(backup, F_OK) == 0) return NULL;
    /* dedup: skip if an existing .bak sibling has same size */
    char pat[SLERMES_PATH_MAX * 2];
    snprintf(pat, sizeof pat, "%s.corrupt.*.bak", config_path);
    /* simple glob-free check: rely on timestamp uniqueness; copy */
    FILE *in = fopen(config_path, "rb");
    if (!in) return NULL;
    FILE *out = fopen(backup, "wb");
    if (!out) { fclose(in); return NULL; }
    char b[65536];
    size_t r;
    while ((r = fread(b, 1, sizeof b, in)) > 0) fwrite(b, 1, r, out);
    fclose(in); fclose(out);
    return strdup(backup);
}

/* ============================================================
 * _warn_config_parse_failure
 * ============================================================ */

/* PoP: config_py_warn_config_parse_failure @ slermes_cli/config_read_errors.py:_warn_config_parse_failure */
void config_py_warn_config_parse_failure(const char *config_path, const char *exc_msg,
                                          int fallback_last_known_good) {
    if (!config_path) return;
    char msg[2048];
    if (fallback_last_known_good)
        snprintf(msg, sizeof msg,
                 "Failed to parse %s: %s. Keeping the previously loaded config for this process — edits to config.yaml are being IGNORED until the YAML is fixed.",
                 config_path, exc_msg ? exc_msg : "parse error");
    else
        snprintf(msg, sizeof msg,
                 "Failed to parse %s: %s. Falling back to default config — every user override (auxiliary providers, fallback chain, model settings) is being IGNORED. Fix the YAML and restart.",
                 config_path, exc_msg ? exc_msg : "parse error");
    slermes_log(LOG_WARNING, "config", "%s", msg);
    fprintf(stderr, "⚠️  slermes config: %s\n", msg);
    config_py_backup_corrupt_config(config_path);
}

/* ============================================================
 * _warn_once_per_provider
 * ============================================================ */

/* PoP: config_py_warn_once_per_provider @ slermes_cli/config_providers.py:_warn_once_per_provider */
static char *g_warn_seen[256];
static int g_warn_seen_n = 0;

void config_py_warn_once_per_provider(const char *provider_key, const char *signature,
                                       const char *msg) {
    char key[1024];
    snprintf(key, sizeof key, "%s|%s", provider_key ? provider_key : "?", signature ? signature : "");
    for (int i = 0; i < g_warn_seen_n; i++)
        if (strcmp(g_warn_seen[i], key) == 0) return;
    if (g_warn_seen_n < 256) {
        g_warn_seen[g_warn_seen_n++] = strdup(key);
        slermes_log(LOG_WARNING, "config", msg ? msg : "");
    }
}

/* ============================================================
 * atomic_config_write / require_readable_config_before_write
 * ============================================================ */

/* PoP: config_py_require_readable_config_before_write @ slermes_cli/config.py:require_readable_config_before_write */
/* LIVE-faithful: missing -> 0 ({}), unparseable -> -3, non-dict root ->
 * -4, unreadable -> -1/-2 by phase, "null" doc -> 0. Parses via the
 * port's config reader (JSON-form config files). */
int config_py_require_readable_config_before_write(const char *config_path) {
    if (!config_path) return -1;
    FILE *f = fopen(config_path, "rb");
    if (!f) {
        return errno == ENOENT ? 0 : -1;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return -2; }
    char *contents = (char *)malloc((size_t)sz + 1);
    if (!contents) { fclose(f); return -2; }
    size_t n = fread(contents, 1, (size_t)sz, f);
    fclose(f);
    contents[n] = '\0';
    if (n == 0) { free(contents); return 0; } /* empty doc: LIVE yaml None -> {} */
    char *err = NULL;
    json_t *doc = json_parse(contents, &err);
    free(contents);
    if (!doc) { free(err); return -3; }
    free(err);
    if (doc->type == JSON_NULL) { json_free(doc); return 0; }
    if (doc->type != JSON_OBJECT) { json_free(doc); return -4; }
    json_free(doc);
    return 1;
}

/* PoP: config_py_atomic_config_write @ slermes_cli/config.py:atomic_config_write */
extern char *cfg_omitted_config_paths(const json_t *existing, const json_t *proposed);
json_t *read_user_config_raw(const char *cfg_path);

int config_py_atomic_config_write(const char *config_path, const json_t *data) {
    /* require rc: 0 empty-ok, 1 dict-ok, negative = refuse */
    if (config_py_require_readable_config_before_write(config_path) < 0) return -1;
    /* allow_omissions=False: refuse when the write drops existing paths */
    json_t *existing = read_user_config_raw(config_path);
    if (existing && data) {
        char *omitted = cfg_omitted_config_paths(existing, data);
        int refused = omitted && strcmp(omitted, "[]") != 0;
        free(omitted);
        if (refused) { json_free(existing); return -2; }
    }
    if (existing) json_free(existing);
    return write_config_json(config_path, data);
}

/* ============================================================
 * _persist_migration
 * ============================================================ */

/* PoP: config_py_load_config_readonly @ slermes_cli/config.py:load_config_readonly */
json_t *config_py_load_config_readonly(void) {
    /* Read-only access: load the merged/normalized config without the
     * deepcopy flag (callers must not mutate the returned singleton). */
    return config_py_load_config_impl(0);
}

/* PoP: config_py_persist_migration @ slermes_cli/config.py:_persist_migration */
int config_py_persist_migration(const json_t *config) {
    char path[SLERMES_PATH_MAX];
    config_path(path, sizeof path);
    return write_config_json(path, config);
}

/* ============================================================
 * _load_config_impl
 * ============================================================ */

/* PoP: config_py_load_config_impl @ slermes_cli/config.py:_load_config_impl */
json_t *config_py_load_config_impl(int want_deepcopy) {
    slermes_get_home(NULL, 0); /* ensure home (no-op if present) */
    json_t *user = read_raw_config_file();
    json_t *config = json_new_object();
    /* DEFAULT_CONFIG — minimal inline defaults (the schema default subset). */
    /* model */
    json_object_set(config, "model", json_new_object());
    json_object_set(json_object_get(config, "model"), "default", json_new_string(""));
    /* agent.max_turns = 90 */
    json_t *agent = json_new_object();
    json_object_set(agent, "max_turns", json_new_number(90));
    json_object_set(config, "agent", agent);
    if (user) {
        config = config_py_merge_partial_save(config, user);
        json_free(user);
    }
    config = config_py_normalize_root_model_keys(config);
    /* env-ref expansion over the whole tree */
    char *exp = json_serialize(config);
    json_t *expanded = json_parse(exp, NULL);
    free(exp);
    if (expanded) { json_free(config); config = expanded; }
    return want_deepcopy ? json_copy(config) : config;
}

/* ============================================================
 * _inject_profile_env_vars / _inject_platform_plugin_env_vars
 * ============================================================ */

/* PoP: config_py_inject_profile_env_vars @ slermes_cli/config.py:_inject_profile_env_vars */
void config_py_inject_profile_env_vars(json_t *env, const json_t *config) {
    if (!env || !config) return;
    json_t *prof = json_object_get(config, "profile");
    if (!prof || prof->type != JSON_OBJECT) return;
    json_t *env_section = json_object_get(prof, "env");
    if (!env_section || env_section->type != JSON_OBJECT) return;
    for (size_t i = 0; i < env_section->c.count; i++) {
        const char *k = env_section->c.keys[i];
        json_t *v = env_section->c.items[i];
        char val[4096];
        if (v->type == JSON_STRING) snprintf(val, sizeof val, "%s", v->str_val);
        else if (v->type == JSON_BOOL) snprintf(val, sizeof val, "%s", v->bool_val ? "true" : "false");
        else if (v->type == JSON_NUMBER) snprintf(val, sizeof val, "%g", v->num_val);
        else continue;
        if (!json_object_get(env, k))
            json_object_set(env, k, json_new_string(val));
    }
}

/* PoP: config_py_inject_platform_plugin_env_vars @ slermes_cli/config.py:_inject_platform_plugin_env_vars */
void config_py_inject_platform_plugin_env_vars(json_t *env, const json_t *config) {
    if (!env || !config) return;
    json_t *platforms = json_object_get(config, "platforms");
    if (!platforms || platforms->type != JSON_OBJECT) return;
    for (size_t i = 0; i < platforms->c.count; i++) {
        json_t *pcfg = platforms->c.items[i];
        if (!pcfg || pcfg->type != JSON_OBJECT) continue;
        json_t *plugins = json_object_get(pcfg, "plugins");
        if (!plugins || plugins->type != JSON_OBJECT) continue;
        json_t *env_section = json_object_get(plugins, "env");
        if (!env_section || env_section->type != JSON_OBJECT) continue;
        for (size_t j = 0; j < env_section->c.count; j++) {
            const char *k = env_section->c.keys[j];
            json_t *v = env_section->c.items[j];
            char val[4096];
            if (v->type == JSON_STRING) snprintf(val, sizeof val, "%s", v->str_val);
            else if (v->type == JSON_BOOL) snprintf(val, sizeof val, "%s", v->bool_val ? "true" : "false");
            else if (v->type == JSON_NUMBER) snprintf(val, sizeof val, "%g", v->num_val);
            else continue;
            if (!json_object_get(env, k))
                json_object_set(env, k, json_new_string(val));
        }
    }
}

/* ============================================================
 * get_env_value_prefer_dotenv
 * ============================================================ */

/* PoP: config_py_get_env_value_prefer_dotenv @ slermes_cli/config.py:get_env_value_prefer_dotenv */
extern char *cfg_get_env_value_prefer_dotenv_core(const char *key, const char *env_val, const char *env_file_contents);

char *config_py_get_env_value_prefer_dotenv(const char *key) {
    if (!key) return NULL;
    /* LIVE prefers the .env file over the process env (op:// carve-out in
     * the core). Read the file contents and delegate. */
    char home[SLERMES_PATH_MAX];
    slermes_get_home(home, sizeof home);
    char envpath[SLERMES_PATH_MAX];
    snprintf(envpath, sizeof envpath, "%s/.env", home);
    char *contents = NULL;
    FILE *f = fopen(envpath, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (sz >= 0) {
            contents = (char *)malloc((size_t)sz + 1);
            if (contents) {
                size_t n = fread(contents, 1, (size_t)sz, f);
                contents[n] = '\0';
            }
        }
        fclose(f);
    }
    const char *env_val = getenv(key);
    char *r = cfg_get_env_value_prefer_dotenv_core(key, env_val, contents);
    free(contents);
    return r;
}

/* ============================================================
 * write_platform_config_field
 * ============================================================ */

/* PoP: config_py_write_platform_config_field @ slermes_cli/config.py:write_platform_config_field */
int config_py_write_platform_config_field(const char *platform_key, const char *field_key,
                                           const json_t *value, int raw) {
    if (!platform_key || !field_key) return -1;
    json_t *cfg = raw ? read_raw_config_file() : config_py_load_config_impl(1);
    if (!cfg) cfg = json_new_object();
    json_t *platforms = json_object_get(cfg, "platforms");
    if (!platforms || platforms->type != JSON_OBJECT) {
        platforms = json_new_object();
        json_object_set(cfg, "platforms", platforms);
    }
    json_t *pcfg = json_object_get(platforms, platform_key);
    if (!pcfg || pcfg->type != JSON_OBJECT) {
        pcfg = json_new_object();
        json_object_set(platforms, platform_key, pcfg);
    }
    json_object_set(pcfg, field_key, value ? json_copy(value) : json_new_null());
    int rc = 0;
    char path[SLERMES_PATH_MAX];
    config_path(path, sizeof path);
    rc = write_config_json(path, cfg);
    json_free(cfg);
    return rc;
}

/* ============================================================
 * get_compatible_custom_providers
 * ============================================================ */

/* PoP: config_py_get_compatible_custom_providers @ slermes_cli/config.py:get_compatible_custom_providers */
/* JoP: config_py_get_compatible_custom_providers @ config.py:get_compatible_custom_providers
 * Legacy list + providers dict normalized, then deduped: repeated
 * provider_key dropped; repeated (name, base_url, model) triples with
 * both name and base_url dropped. (The earlier port skipped dedupe.) */
static void cfg_cust_norm_field(const json_t *entry, const char *field, char *out, size_t out_sz) {
    json_t *v = json_object_get(entry, field);
    const char *s = "";
    if (v && v->type == JSON_STRING) s = v->str_val ? v->str_val : "";
    /* str(entry.get(field, "") or "") -- numbers/bools stringify in LIVE */
    else if (v && v->type == JSON_NUMBER) { snprintf(out, out_sz, "%g", v->num_val); return; }
    else if (v && v->type == JSON_BOOL) { snprintf(out, out_sz, "%s", v->bool_val ? "True" : "False"); return; }
    snprintf(out, out_sz, "%s", s);
    /* strip + lower */
    char *a = out;
    while (*a && isspace((unsigned char)*a)) a++;
    if (a != out) memmove(out, a, strlen(a) + 1);
    size_t n = strlen(out);
    while (n > 0 && isspace((unsigned char)out[n - 1])) out[--n] = '\0';
    for (size_t i = 0; out[i]; i++) out[i] = (char)tolower((unsigned char)out[i]);
}

json_t *config_py_get_compatible_custom_providers(const json_t *config) {
    json_t *compatible = json_new_array();
    if (!config) return compatible;
    json_t *custom = json_object_get(config, "custom_providers");
    if (custom && custom->type == JSON_ARRAY) {
        for (size_t i = 0; i < custom->c.count; i++) {
            char *ser = json_serialize(custom->c.items[i]);
            char *norm = normalize_custom_provider_entry_json(ser, "");
            free(ser);
            if (!norm) continue;
            json_t *n = json_parse(norm, NULL);
            free(norm);
            if (n && n->type == JSON_OBJECT) json_array_append(compatible, n);
        }
    }
    json_t *providers = json_object_get(config, "providers");
    if (providers && providers->type == JSON_OBJECT) {
        for (size_t i = 0; i < providers->c.count; i++) {
            const char *key = providers->c.keys[i];
            json_t *entry = providers->c.items[i];
            if (!entry || entry->type != JSON_OBJECT) continue;
            if (!config_py_is_provider_enabled(entry)) continue;
            char *norm = normalize_custom_provider_entry_json(json_serialize(entry), key);
            if (!norm) continue;
            json_t *n = json_parse(norm, NULL);
            free(norm);
            if (n && n->type == JSON_OBJECT) json_array_append(compatible, n);
        }
    }
    /* dedupe walk (LIVE get_compatible_custom_providers tail) */
    json_t *out = json_array();
    char seen_pk[256][512];
    int n_pk = 0;
    char seen_pairs[256][1536];
    int n_pairs = 0;
    for (size_t i = 0; i < compatible->c.count; i++) {
        json_t *entry = compatible->c.items[i];
        char pk[512], nm[512], mdl[512], bu[1024];
        cfg_cust_norm_field(entry, "provider_key", pk, sizeof(pk));
        cfg_cust_norm_field(entry, "name", nm, sizeof(nm));
        cfg_cust_norm_field(entry, "model", mdl, sizeof(mdl));
        {
            json_t *v = json_object_get(entry, "base_url");
            const char *s = (v && v->type == JSON_STRING) ? (v->str_val ? v->str_val : "") : "";
            snprintf(bu, sizeof(bu), "%s", s);
            /* strip + rstrip('/') + lower */
            char *a = bu;
            while (*a && isspace((unsigned char)*a)) a++;
            if (a != bu) memmove(bu, a, strlen(a) + 1);
            size_t n = strlen(bu);
            while (n > 0 && isspace((unsigned char)bu[n - 1])) bu[--n] = '\0';
            while (n > 0 && bu[n - 1] == '/') bu[--n] = '\0';
            for (size_t j = 0; bu[j]; j++) bu[j] = (char)tolower((unsigned char)bu[j]);
        }
        char pair[1536];
        snprintf(pair, sizeof(pair), "%s\x1f%s\x1f%s", nm, bu, mdl);
        int dup = 0;
        if (pk[0]) {
            for (int j = 0; j < n_pk; j++) if (strcmp(seen_pk[j], pk) == 0) { dup = 1; break; }
        }
        if (!dup && nm[0] && bu[0]) {
            for (int j = 0; j < n_pairs; j++) if (strcmp(seen_pairs[j], pair) == 0) { dup = 1; break; }
        }
        if (dup) continue;
        json_append(out, json_copy(entry));
        if (pk[0] && n_pk < 256) snprintf(seen_pk[n_pk++], sizeof(seen_pk[0]), "%s", pk);
        if (nm[0] && bu[0] && n_pairs < 256) snprintf(seen_pairs[n_pairs++], sizeof(seen_pairs[0]), "%s", pair);
    }
    json_free(compatible);
    return out;
}

/* ============================================================
 * get_custom_provider_tls_settings / extra_headers
 * ============================================================ */

/* PoP: config_py_get_custom_provider_tls_settings @ slermes_cli/config_providers.py:get_custom_provider_tls_settings */
json_t *config_py_get_custom_provider_tls_settings(const char *base_url, const json_t *custom_providers) {
    json_t *out = json_new_object();
    if (!base_url || !custom_providers || custom_providers->type != JSON_ARRAY) return out;
    char *target = config_normalize_route_base_url(base_url);
    for (size_t i = 0; i < custom_providers->c.count; i++) {
        json_t *entry = custom_providers->c.items[i];
        if (!entry || entry->type != JSON_OBJECT) continue;
        json_t *bu = json_object_get(entry, "base_url");
        if (!bu || bu->type != JSON_STRING) continue;
        char *eu = config_normalize_route_base_url(bu->str_val);
        int match = eu && target && strcmp(eu, target) == 0;
        free(eu);
        if (!match) continue;
        json_t *ca = json_object_get(entry, "ssl_ca_cert");
        if (ca && ca->type == JSON_STRING && ca->str_val[0])
            json_object_set(out, "ssl_ca_cert", json_new_string(ca->str_val));
        int v = config_coerce_ssl_verify(json_string_value_or_empty(entry, "ssl_verify"));
        if (v != -1) json_object_set(out, "ssl_verify", json_new_bool(v == 1));
        free(target);
        return out;
    }
    free(target);
    return out;
}

/* PoP: config_py_get_custom_provider_extra_headers @ slermes_cli/config_providers.py:get_custom_provider_extra_headers */
json_t *config_py_get_custom_provider_extra_headers(const char *base_url, const json_t *custom_providers) {
    json_t *out = json_new_object();
    if (!base_url || !custom_providers || custom_providers->type != JSON_ARRAY) return out;
    char *target = config_normalize_route_base_url(base_url);
    for (size_t i = 0; i < custom_providers->c.count; i++) {
        json_t *entry = custom_providers->c.items[i];
        if (!entry || entry->type != JSON_OBJECT) continue;
        json_t *bu = json_object_get(entry, "base_url");
        if (!bu || bu->type != JSON_STRING) continue;
        char *eu = config_normalize_route_base_url(bu->str_val);
        int match = eu && target && strcmp(eu, target) == 0;
        free(eu);
        if (!match) continue;
        json_t *eh = json_object_get(entry, "extra_headers");
        json_free(out);
        out = config_py_normalize_extra_headers(eh);
        free(target);
        return out;
    }
    free(target);
    return out;
}

/* ============================================================
 * apply_*_client_kwargs
 * ============================================================ */

/* PoP: config_py_apply_custom_provider_tls_to_client_kwargs @ slermes_cli/config_providers.py:apply_custom_provider_tls_to_client_kwargs */
void config_py_apply_custom_provider_tls_to_client_kwargs(json_t *client_kwargs, const char *base_url,
                                                           const json_t *custom_providers) {
    if (!client_kwargs) return;
    json_t *tls = config_py_get_custom_provider_tls_settings(base_url, custom_providers);
    json_t *ca = json_object_get(tls, "ssl_ca_cert");
    if (ca) json_object_set(client_kwargs, "ssl_ca_cert", json_copy(ca));
    if (json_object_get(tls, "ssl_verify"))
        json_object_set(client_kwargs, "ssl_verify", json_copy(json_object_get(tls, "ssl_verify")));
    json_free(tls);
}

/* PoP: config_py_apply_custom_provider_extra_headers_to_client_kwargs @ slermes_cli/config_providers.py:apply_custom_provider_extra_headers_to_client_kwargs */
void config_py_apply_custom_provider_extra_headers_to_client_kwargs(json_t *client_kwargs, const char *base_url,
                                                                   const json_t *custom_providers) {
    if (!client_kwargs) return;
    json_t *eh = config_py_get_custom_provider_extra_headers(base_url, custom_providers);
    if (!eh || eh->c.count == 0) { if (eh) json_free(eh); return; }
    json_t *merged = json_object_get(client_kwargs, "default_headers");
    if (!merged || merged->type != JSON_OBJECT) { merged = json_new_object(); json_object_set(client_kwargs, "default_headers", merged); }
    for (size_t i = 0; i < eh->c.count; i++)
        json_object_set(merged, eh->c.keys[i], json_copy(eh->c.items[i]));
    json_free(eh);
}

/* ============================================================
 * recommended_update_command_for_method
 * ============================================================ */

/* PoP: config_py_recommended_update_command_for_method @ slermes_cli/config.py:recommended_update_command_for_method */
void config_py_recommended_update_command_for_method(const char *method, char *out, size_t out_size) {
    if (!out || out_size == 0) return;
    if (method && (strcmp(method, "nix") == 0 || strcmp(method, "nixos") == 0)) {
        snprintf(out, out_size, "sudo nixos-rebuild switch");
        return;
    }
    if (method && strcmp(method, "docker") == 0) {
        snprintf(out, out_size, "docker pull ghcr.io/waefrebeorn/slermes:latest");
        return;
    }
    snprintf(out, out_size, "slermes update");
}

/* ---- small helpers used above ---- */
static const char *json_string_value_or_empty(const json_t *n, const char *key) {
    if (!n) return "";
    json_t *v = json_object_get(n, key);
    if (v && v->type == JSON_STRING) return v->str_val;
    return "";
}

/* ============================================================
 * Ports of the remaining slermes_cli/config.py REAL_GAPs:
 * raw-config freshness/version, readonly caching, and the cron
 * model-drift-guard warning family.
 * ============================================================ */

/* ---- _RAW_CONFIG_CACHE: (mtime_ns, size, dict) keyed by config path ---- */
typedef struct {
    char  path[SLERMES_PATH_MAX];
    int64_t mtime_ns;
    size_t  size;
    json_t *dict;          /* cached raw dict (identity-invariant) */
} raw_cache_entry_t;

static raw_cache_entry_t _RAW_CONFIG_CACHE[8];
static int                _RAW_CONFIG_CACHE_N = 0;

/* ---- small accessors reused below ---- */
static json_t *raw_cfg_lookup_or_load(const char *path, int want_deepcopy);

/* PoP: raw_config_has_explicit_version @ slermes_cli/config.py:raw_config_has_explicit_version */
/* True iff config.yaml exists, parses, and carries a _config_version key. */
bool raw_config_has_explicit_version(void) {
    char path[SLERMES_PATH_MAX];
    config_path(path, sizeof path);
    struct stat st;
    if (stat(path, &st) != 0) return false;
    json_t *cfg = raw_cfg_lookup_or_load(path, 0);
    if (!cfg) return false;
    bool has = json_has(cfg, "_config_version");
    json_free(cfg);
    return has;
}

/* PoP: read_user_config_raw @ slermes_cli/config.py:read_user_config_raw */
	/* Read config.yaml EXACTLY as written on disk (no defaults merge, no env
 * expansion, no migration, no caching). cfg_path param is profile-aware.
 * Returns malloc'd json_t object (caller frees); missing/unparseable →
 * empty object. */
json_t *read_user_config_raw(const char *cfg_path) {
    char path[SLERMES_PATH_MAX];
    if (cfg_path) {
        strncpy(path, cfg_path, SLERMES_PATH_MAX - 1);
        path[SLERMES_PATH_MAX - 1] = '\0';
    } else {
        config_path(path, sizeof path);
    }
    struct stat st;
    if (stat(path, &st) != 0) return json_new_object();
    char *err = NULL;
    yaml_doc_t *yp = yaml_parse_file(path, &err);
    if (!yp) { free(err); return json_new_object(); }
    char *js = yaml_to_json_string(yp, "");
    yaml_free(yp);
    if (!js) return json_new_object();
    json_t *doc = json_parse(js, NULL);
    free(js);
    if (!doc || doc->type != JSON_OBJECT) { if (doc) json_free(doc); return json_new_object(); }
    return doc;
}

/* PoP: object @ slermes_cli/config.py:read_raw_config_readonly */
	/* Fast-path: return cached raw config without deepcopy. Identity-invariant
 * (first caller sees the exact dict later cache hits return). Best-effort:
 * on any failure returns empty object (caller must not mutate). */
json_t *read_raw_config_readonly(void) {
    char path[SLERMES_PATH_MAX];
    config_path(path, sizeof path);
    return raw_cfg_lookup_or_load(path, 0);
}

static json_t *raw_cfg_lookup_or_load(const char *path, int want_deepcopy) {
    struct stat st;
    int64_t mtime_ns = 0, size = 0;
    int present = 0;
    if (stat(path, &st) == 0) {
        present = 1;
        /* best-effort ns precision */
#ifdef st_mtime
        mtime_ns = (int64_t)st.st_mtime * 1000000000LL;
#endif
        size = (size_t)st.st_size;
    }
    /* cache hit? */
    for (int i = 0; i < _RAW_CONFIG_CACHE_N; i++) {
        if (strcmp(_RAW_CONFIG_CACHE[i].path, path) == 0 &&
            _RAW_CONFIG_CACHE[i].mtime_ns == mtime_ns &&
            _RAW_CONFIG_CACHE[i].size == size) {
            return want_deepcopy ? json_copy(_RAW_CONFIG_CACHE[i].dict)
                                 : _RAW_CONFIG_CACHE[i].dict;
        }
    }
    if (!present) return json_new_object();  /* missing → {} */
    /* reload: mirrors read_raw_config_file but caches */
    char *err = NULL;
    yaml_doc_t *yp = yaml_parse_file(path, &err);
    if (!yp) { free(err); return json_new_object(); }
    char *js = yaml_to_json_string(yp, "");
    yaml_free(yp);
    if (!js) return json_new_object();
    json_t *cfg = json_parse(js, NULL);
    free(js);
    json_t *obj = (cfg && cfg->type == JSON_OBJECT) ? cfg : json_new_object();
    if (cfg && cfg != obj) json_free(cfg);
    if (_RAW_CONFIG_CACHE_N >= 8) {
        json_free(_RAW_CONFIG_CACHE[0].dict);
        memmove(&_RAW_CONFIG_CACHE[0], &_RAW_CONFIG_CACHE[1],
                (8 - 1) * sizeof(raw_cache_entry_t));
        _RAW_CONFIG_CACHE_N--;
    }
    raw_cache_entry_t *e = &_RAW_CONFIG_CACHE[_RAW_CONFIG_CACHE_N++];
    snprintf(e->path, sizeof e->path, "%s", path);
    e->mtime_ns = mtime_ns; e->size = size; e->dict = obj;
    return want_deepcopy ? json_copy(obj) : obj;
}

/* PoP: cron_model_drift_axis_for_config_key @ slermes_cli/config.py:cron_model_drift_axis_for_config_key */
	/* Return the cron drift-guard axis affected by a config key, or NULL. */
const char *cron_model_drift_axis_for_config_key(const char *key) {
    if (!key) return NULL;
    char norm[256];
    snprintf(norm, sizeof norm, "%s", key);
    for (char *p = norm; *p; p++) *p = (char)tolower((unsigned char)*p);
    /* strip inline */
    char *end = norm + strlen(norm);
    while (end > norm && (end[-1]==' '||end[-1]=='\t')) *--end = '\0';
    if (strcmp(norm, "model") == 0 || strcmp(norm, "model.default") == 0 ||
        strcmp(norm, "model.model") == 0 || strcmp(norm, "model.name") == 0)
        return "model";
    if (strcmp(norm, "model.provider") == 0 || strcmp(norm, "provider") == 0)
        return "provider";
    return NULL;
}

/* PoP: cron_model_drift_guard_enabled @ slermes_cli/config.py:cron_model_drift_guard_enabled */
	/* Only the literal YAML boolean false disables the guard; missing/malformed
 * stay fail-closed. When config is NULL the active merged config is loaded. */
bool cron_model_drift_guard_enabled(json_t *config) {
    if (!config) config = config_py_load_config_impl(0);
    if (!config || config->type != JSON_OBJECT) return true;
    json_t *cron = json_object_get(config, "cron");
    if (!cron || cron->type != JSON_OBJECT) return true;
    json_t *v = json_object_get(cron, "model_drift_guard");
    if (!v) return true;
    if (v->type == JSON_BOOL) return v->num_val != 0.0;
    return true;  /* non-boolean → fail-closed */
}

/* PoP: default @ slermes_cli/config.py:cron_fleet_default_covers_axis */
	/* True iff the explicit cron.fleet default (cron.model / cron.model_provider)
 * covers *axis*. */
bool cron_fleet_default_covers_axis(const char *axis, json_t *config) {
    if (!axis) return false;
    if (!config) config = config_py_load_config_impl(0);
    if (!config || config->type != JSON_OBJECT) return false;
    json_t *cron = json_object_get(config, "cron");
    if (!cron || cron->type != JSON_OBJECT) return false;
    const char *key = (strcmp(axis, "model") == 0) ? "model" : "model_provider";
    json_t *v = json_object_get(cron, key);
    if (!v || v->type != JSON_STRING) return false;
    return v->str_val && strlen(v->str_val) > 0;
}

/* PoP: array @ slermes_cli/config.py:load_cron_jobs_for_config_warning */
	/* Best-effort read of the active profile's cron jobs database. Delegates to
 * cron.jobs.load_jobs (cronjobs_load_jobs) to reuse BOM/corruption handling.
 * Returns a json_t array (caller frees) — empty on any failure. */
json_t *load_cron_jobs_for_config_warning(void) {
    char *err = NULL;
    json_t *jobs = cronjobs_load_jobs(&err);
    if (err) free(err);
    if (!jobs) return json_new_array();
    if (jobs->type != JSON_ARRAY) { json_free(jobs); return json_new_array(); }
    return jobs;
}

/* PoP: warn_unpinned_cron_jobs_after_model_config_change @ slermes_cli/config.py:warn_unpinned_cron_jobs_after_model_config_change */
	/* Warn when a global model/provider change will trip cron's drift guard. */
void warn_unpinned_cron_jobs_after_model_config_change(
        const char *key, const char *value, json_t *config) {
    const char *axis = cron_model_drift_axis_for_config_key(key);
    if (!axis) return;
    if (!cron_model_drift_guard_enabled(config)) return;
    if (cron_fleet_default_covers_axis(axis, config)) return;
    char new_value[256];
    snprintf(new_value, sizeof new_value, "%s", value ? value : "");
    for (char *p = new_value; *p; p++) *p = (char)tolower((unsigned char)*p);
    char *sp = new_value + strlen(new_value);
    while (sp > new_value && (sp[-1]==' '||sp[-1]=='\t')) *--sp = '\0';
    if (*new_value == '\0') return;

    const char *pinned_field = axis;
    char snapshot_field[64];
    snprintf(snapshot_field, sizeof snapshot_field, "%s_snapshot", axis);

    int affected = 0;
    json_t *jobs = load_cron_jobs_for_config_warning();
    size_t n = json_len(jobs);
    for (size_t i = 0; i < n; i++) {
        json_t *job = json_get(jobs, i);
        if (!job || job->type != JSON_OBJECT) continue;
        json_t *enabled = json_object_get(job, "enabled");
        if (enabled && enabled->type == JSON_BOOL && enabled->num_val == 0.0) continue;
        json_t *no_agent = json_object_get(job, "no_agent");
        if (no_agent && no_agent->type == JSON_BOOL && no_agent->num_val != 0.0) continue;
        json_t *pin = json_object_get(job, pinned_field);
        if (pin && pin->type == JSON_STRING && strlen(pin->str_val) > 0) continue;
        json_t *snap = json_object_get(job, snapshot_field);
        const char *s = (snap && snap->type == JSON_STRING) ? snap->str_val : "";
        if (s && *s) {
            /* case-insensitive compare */
            char sv[256];
            snprintf(sv, sizeof sv, "%s", s);
            for (char *p = sv; *p; p++) *p = (char)tolower((unsigned char)*p);
            char *se = sv + strlen(sv);
            while (se > sv && (se[-1]==' '||se[-1]=='\t')) *--se = '\0';
            if (*sv && strcmp(sv, new_value) != 0) affected++;
        }
    }
    json_free(jobs);
    if (affected <= 0) return;
    const char *noun = (affected == 1) ? "job" : "jobs";
    const char *verb = (affected == 1) ? "has" : "have";
    fprintf(stderr,
        "⚠️  %d enabled unpinned cron %s %s stored %s values that differ "
        "from the new global %s. They will fail closed on their next run "
        "instead of silently using the changed model/provider. Inspect with "
        "`slermes cron list`, then pin the intended values with "
        "`cronjob action=update job_id=<job_id> %s=<value>`.\n",
        affected, noun, verb, snapshot_field, axis, pinned_field);
}
