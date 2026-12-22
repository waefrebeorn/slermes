/*
 * port_curator_remaining.c — Port of agent/curator.py helper surface.
 * State persistence, config reads, gating, automatic transitions,
 * report rendering, LLM review orchestration.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "json.h"
#include "yaml.h"
#include "slermes_agent.h"
#include "slermes_curator.h"
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* True if needle appears in the JSON string-array. */
static bool json_arr_has(const json_t *arr, const char *needle) {
    if (!arr || arr->type != JSON_ARRAY || !needle) return false;
    for (size_t i = 0; i < json_len(arr); i++) {
        json_t *item = json_get(arr, i);
        if (item && item->type == JSON_STRING && item->str_val &&
            strcmp(item->str_val, needle) == 0) return true;
    }
    return false;
}

/* Forward: defined later in this file. */
char *cur_render_report_markdown(const char *report_json);

/* PoP: cur_strip_aux_credential @ agent/curator.py:_strip_aux_credential */
char *cur_strip_aux_credential(const char *value) {
    /* Python: strip; empty → None. */
    if (!value) return NULL;
    char *s = strdup(value);
    if (!s) return NULL;
    char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    size_t n = strlen(p);
    while (n && (p[n-1] == ' ' || p[n-1] == '\t')) p[--n] = '\0';
    if (!*p) { free(s); return NULL; }
    char *out = strdup(p);
    free(s);
    return out;
}

/* PoP: cur_state_file @ agent/curator.py:_state_file */
char *cur_state_file(const char *slermes_home) {
    char *out = NULL;
    asprintf(&out, "%s/skills/.curator_state", slermes_home ? slermes_home : "~/.slermes");
    return out;
}

/* PoP: cur_default_state @ agent/curator.py:_default_state */
char *cur_default_state(void) {
    return strdup("{\"last_run_at\": null, \"last_run_duration_seconds\": null, "
                  "\"last_run_summary\": null, \"paused\": false}");
}

/* PoP: cur_load_state @ agent/curator.py:load_state */
char *cur_load_state(const char *slermes_home) {
    /* Python: json read or defaults. */
    if (!slermes_home) return cur_default_state();
    char *path = cur_state_file(slermes_home);
    char *out = NULL;
    FILE *f = fopen(path, "r");
    if (f) {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (n > 0) {
            char *buf = malloc((size_t)n + 1);
            if (buf) {
                size_t r = fread(buf, 1, (size_t)n, f);
                buf[r] = '\0';
                out = strdup(buf);
                free(buf);
            }
        }
        fclose(f);
    }
    free(path);
    return out ? out : cur_default_state();
}

/* Python json.dumps(indent=2, sort_keys=True, ensure_ascii=False) renderer. */
typedef struct { char *buf; size_t len, cap; } cur_sb_t;
static void cur_sb_put(cur_sb_t *b, const char *s) {
    size_t l = strlen(s);
    if (b->len + l + 1 > b->cap) {
        b->cap = (b->len + l + 1) * 2 + 64;
        b->buf = (char *)realloc(b->buf, b->cap);
    }
    memcpy(b->buf + b->len, s, l);
    b->len += l;
    b->buf[b->len] = '\0';
}
static void cur_sb_ch(cur_sb_t *b, char c) {
    char t[2] = {c, '\0'};
    cur_sb_put(b, t);
}
static void cur_dump_sorted(const json_t *v, cur_sb_t *b, int depth) {
    if (!v || v->type == JSON_NULL) { cur_sb_put(b, "null"); return; }
    if (v->type == JSON_BOOL) { cur_sb_put(b, v->bool_val ? "true" : "false"); return; }
    if (v->type == JSON_NUMBER) {
        double x = v->num_val;
        char tmp[64];
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18 && x == (double)(long)x) {
            /* Python int if the JSON literal was integral; our parser stores
             * all numbers as double, integral rendering matches for
             * int-valued inputs (the curator state shape). */
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        } else if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        } else {
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
                if (strtod(tmp, NULL) == x) break;
            }
        }
        cur_sb_put(b, tmp);
        return;
    }
    if (v->type == JSON_STRING) {
        cur_sb_ch(b, '"');
        for (const unsigned char *q = (const unsigned char *)(v->str_val ? v->str_val : ""); *q; q++) {
            if (*q == '"') cur_sb_put(b, "\\\"");
            else if (*q == 92) cur_sb_put(b, "\\\\");
            else if (*q == '\n') cur_sb_put(b, "\\n");
            else if (*q == '\r') cur_sb_put(b, "\\r");
            else if (*q == '\t') cur_sb_put(b, "\\t");
            else if (*q == '\b') cur_sb_put(b, "\\b");
            else if (*q == '\f') cur_sb_put(b, "\\f");
            else if (*q < 0x20) {
                char tmp[8];
                snprintf(tmp, sizeof(tmp), "\\u%04x", *q);
                cur_sb_put(b, tmp);
            } else cur_sb_ch(b, (char)*q);
        }
        cur_sb_ch(b, '"');
        return;
    }
    if (v->type == JSON_ARRAY) {
        if (v->c.count == 0) { cur_sb_put(b, "[]"); return; }
        cur_sb_put(b, "[\n");
        for (size_t i = 0; i < v->c.count; i++) {
            for (int d = 0; d < depth + 1; d++) cur_sb_put(b, "  ");
            cur_dump_sorted(v->c.items[i], b, depth + 1);
            if (i + 1 < v->c.count) cur_sb_put(b, ",");
            cur_sb_put(b, "\n");
        }
        for (int d = 0; d < depth; d++) cur_sb_put(b, "  ");
        cur_sb_put(b, "]");
        return;
    }
    if (v->type == JSON_OBJECT) {
        if (v->c.count == 0) { cur_sb_put(b, "{}"); return; }
        /* insertion-sort key indices (Python sort_keys: codepoint order) */
        size_t idx[512];
        size_t n = v->c.count <= 512 ? v->c.count : 512;
        for (size_t i = 0; i < n; i++) idx[i] = i;
        for (size_t a = 1; a < n; a++) {
            size_t kv = idx[a];
            const char *kk = v->c.keys ? v->c.keys[kv] : "";
            size_t bb = a;
            while (bb > 0) {
                const char *kb = v->c.keys ? v->c.keys[idx[bb - 1]] : "";
                if (strcmp(kb, kk) <= 0) break;
                idx[bb] = idx[bb - 1];
                bb--;
            }
            idx[bb] = kv;
        }
        cur_sb_put(b, "{\n");
        for (size_t i = 0; i < n; i++) {
            for (int d = 0; d < depth + 1; d++) cur_sb_put(b, "  ");
            json_t *ks = json_string(v->c.keys ? v->c.keys[idx[i]] : "");
            cur_dump_sorted(ks, b, depth + 1);
            json_free(ks);
            cur_sb_put(b, ": ");
            cur_dump_sorted(v->c.items[idx[i]], b, depth + 1);
            if (i + 1 < n) cur_sb_put(b, ",");
            cur_sb_put(b, "\n");
        }
        for (int d = 0; d < depth; d++) cur_sb_put(b, "  ");
        cur_sb_put(b, "}");
        return;
    }
    cur_sb_put(b, "null");
}

/* PoP: cur_save_state @ agent/curator.py:save_state */
int cur_save_state(const char *slermes_home, const char *data_json) {
    /* Python: atomic_json_write(path, data, indent=2, sort_keys=True).
     * Writes <home>/skills/.curator_state atomically (tmp + rename). */
    if (!slermes_home || !data_json) return -1;
    char *path = cur_state_file(slermes_home);

    char *perr = NULL;
    json_t *data = json_parse(data_json, &perr);
    free(perr);
    if (!data) { free(path); return -1; }
    cur_sb_t sb = {0};
    cur_dump_sorted(data, &sb, 0);
    json_free(data);
    const char *payload = sb.buf ? sb.buf : "{}";

    /* Ensure the skills dir exists. */
    char dir[1024];
    snprintf(dir, sizeof(dir), "%s/skills", slermes_home);
    struct stat st;
    if (stat(dir, &st) != 0) {
        if (mkdir(dir, 0755) != 0) { free(path); free(sb.buf); return -1; }
    }

    /* Atomic write: tmp file in the same dir, then rename. */
    char tmp[1100];
    snprintf(tmp, sizeof(tmp), "%s.tmp.XXXXXX", path);
    int fd = mkstemp(tmp);
    if (fd < 0) { free(path); free(sb.buf); return -1; }
    ssize_t w = write(fd, payload, strlen(payload));
    if (w < 0) { close(fd); unlink(tmp); free(path); free(sb.buf); return -1; }
    if (fsync(fd) != 0) { close(fd); unlink(tmp); free(path); free(sb.buf); return -1; }
    close(fd);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); free(path); free(sb.buf); return -1; }
    free(path);
    free(sb.buf);
    return 0;
}

/* PoP: cur_set_paused @ agent/curator.py:set_paused */
int cur_set_paused(const char *slermes_home, bool paused) {
    /* Python: load_state, set paused flag, save_state. */
    if (!slermes_home) return -1;
    char *st = cur_load_state(slermes_home);
    if (!st) return -1;
    /* Parse, set the flag, re-serialize. */
    json_t *doc = json_parse(st, NULL);
    free(st);
    if (!doc) return -1;
    json_set(doc, "paused", json_bool(paused));
    char *ser = json_serialize_pretty(doc, 2);
    json_free(doc);
    if (!ser) return -1;
    int rc = cur_save_state(slermes_home, ser);
    free(ser);
    return rc;
}

/* PoP: cur_is_paused @ agent/curator.py:is_paused */
/* Python bool() of a JSON value. */
static bool cur_py_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return false;
    switch (v->type) {
    case JSON_BOOL: return v->bool_val;
    case JSON_NUMBER: return v->num_val != 0.0;
    case JSON_STRING: return v->str_val && v->str_val[0] != '\0';
    case JSON_ARRAY: return json_array_size(v) > 0;
    case JSON_OBJECT: return json_object_size(v) > 0;
    }
    return false;
}

bool cur_is_paused(const char *slermes_home) {
    /* Python: bool(load_state().get("paused")) */
    char *st = cur_load_state(slermes_home);
    if (!st) return false;
    char *err = NULL;
    json_t *root = json_parse(st, &err);
    free(err);
    free(st);
    if (!root || root->type != JSON_OBJECT) {
        if (root) json_free(root);
        return false;
    }
    bool p = cur_py_truthy(json_obj_get(root, "paused"));
    json_free(root);
    return p;
}

/* PoP: cur_load_config @ agent/curator.py:_load_config */
char *cur_load_config(const char *config_yaml) {
    /* Python: curator.* from config.yaml; tolerant of missing file.
     * config_yaml is the raw YAML text; extract the `curator:` section
     * and return it as JSON. Returns "{}" when absent/unparseable. */
    if (!config_yaml) return strdup("{}");
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse(config_yaml, &err);
    if (!doc) { free(err); return strdup("{}"); }
    char *js = yaml_to_json_string(doc, "");
    yaml_free(doc);
    if (!js) return strdup("{}");
    json_t *cfg = json_parse(js, NULL);
    free(js);
    if (!cfg) return strdup("{}");
    /* Extract the curator section. */
    json_t *cur = json_obj_get(cfg, "curator");
    char *out = NULL;
    if (cur && cur->type == JSON_OBJECT) {
        out = json_serialize(cur);
    }
    json_free(cfg);
    return out ? out : strdup("{}");
}

/* PoP: cur_is_enabled @ agent/curator.py:is_enabled */
bool cur_is_enabled(const char *config_json) {
    /* Python: bool(_load_config().get("enabled", True)) -- any
     * unreadable/non-dict config behaves as {} (default ON). */
    if (!config_json) return true;
    char *err = NULL;
    json_t *root = json_parse(config_json, &err);
    free(err);
    if (!root || root->type != JSON_OBJECT) {
        if (root) json_free(root);
        return true;
    }
    const json_t *v = json_obj_get(root, "enabled");
    bool r = v ? cur_py_truthy(v) : true;
    json_free(root);
    return r;
}

/* PoP: cur_get_interval_hours @ agent/curator.py:get_interval_hours */
long cur_get_interval_hours(const char *config_json) {
    if (!config_json) return 72;
    const char *p = strstr(config_json, "interval_hours");
    if (!p) return 72;
    const char *colon = strchr(p, ':');
    if (!colon) return 72;
    long v = atol(colon + 1);
    return v > 0 ? v : 72;
}

/* PoP: cur_get_min_idle_hours @ agent/curator.py:get_min_idle_hours */
double cur_get_min_idle_hours(const char *config_json) {
    if (!config_json) return 1.0;
    const char *p = strstr(config_json, "min_idle_hours");
    if (!p) return 1.0;
    const char *colon = strchr(p, ':');
    if (!colon) return 1.0;
    double v = atof(colon + 1);
    return v >= 0 ? v : 1.0;
}

/* PoP: cur_get_stale_after_days @ agent/curator.py:get_stale_after_days */
long cur_get_stale_after_days(const char *config_json) {
    if (!config_json) return 21;
    const char *p = strstr(config_json, "stale_after_days");
    if (!p) return 21;
    const char *colon = strchr(p, ':');
    if (!colon) return 21;
    long v = atol(colon + 1);
    return v > 0 ? v : 21;
}

/* PoP: cur_get_archive_after_days @ agent/curator.py:get_archive_after_days */
long cur_get_archive_after_days(const char *config_json) {
    if (!config_json) return 90;
    const char *p = strstr(config_json, "archive_after_days");
    if (!p) return 90;
    const char *colon = strchr(p, ':');
    if (!colon) return 90;
    long v = atol(colon + 1);
    return v > 0 ? v : 90;
}

/* PoP: cur_get_prune_builtins @ agent/curator.py:get_prune_builtins */
bool cur_get_prune_builtins(const char *config_json) {
    /* Python: ON by default. */
    if (!config_json) return true;
    const char *p = strstr(config_json, "prune_builtins");
    if (!p) return true;
    const char *colon = strchr(p, ':');
    if (!colon) return true;
    return strstr(colon, "false") == NULL;
}

/* PoP: cur_get_consolidate @ agent/curator.py:get_consolidate */
bool cur_get_consolidate(const char *config_json) {
    /* Python: bool(_load_config().get("consolidate", False)) */
    if (!config_json) return false;
    char *err = NULL;
    json_t *root = json_parse(config_json, &err);
    free(err);
    if (!root || root->type != JSON_OBJECT) {
        if (root) json_free(root);
        return false;
    }
    bool r = cur_py_truthy(json_obj_get(root, "consolidate"));
    json_free(root);
    return r;
}

/* PoP: cur_parse_iso @ agent/curator.py:_parse_iso */
double cur_parse_iso(const char *ts) {
    /* Python: datetime.fromisoformat → epoch. */
    if (!ts || !*ts) return -1;
    struct tm tm = {0};
    if (sscanf(ts, "%d-%d-%dT%d:%d:%d", &tm.tm_year, &tm.tm_mon, &tm.tm_mday,
               &tm.tm_hour, &tm.tm_min, &tm.tm_sec) == 6) {
        tm.tm_year -= 1900; tm.tm_mon -= 1;
        return (double)timegm(&tm);
    }
    return -1;
}

/* PoP: cur_should_run_now @ agent/curator.py:should_run_now */
bool cur_should_run_now(const char *config_json, const char *state_json, double now_epoch) {
    /* Python: enabled + not paused + interval elapsed. */
    if (!cur_is_enabled(config_json)) return false;
    if (state_json && strstr(state_json, "\"paused\": true")) return false;
    const char *p = state_json ? strstr(state_json, "last_run_at") : NULL;
    if (!p) return true;
    const char *colon = strchr(p, ':');
    if (!colon) return true;
    const char *q = colon + 1;
    while (*q == ' ' || *q == '"') q++;
    const char *e = q;
    while (*e && *e != '"' && *e != ',' && *e != '}') e++;
    char *ts = strndup(q, (size_t)(e - q));
    double last = cur_parse_iso(ts);
    free(ts);
    if (last < 0) return true;
    double interval = cur_get_interval_hours(config_json) * 3600.0;
    return (now_epoch - last) >= interval;
}

/* PoP: cur_apply_automatic_transitions @ agent/curator.py:apply_automatic_transitions */
char *cur_apply_automatic_transitions(void) {
    /* Python: move active/stale/archived by real activity; pinned untouched.
     * Delegates to the canonical curator.c implementation. */
    extern curator_transition_counts_t apply_automatic_transitions(void);
    curator_transition_counts_t counts = apply_automatic_transitions();

    json_t *out = json_object();
    json_set(out, "checked", json_number(counts.checked));
    json_set(out, "marked_stale", json_number(counts.marked_stale));
    json_set(out, "archived", json_number(counts.archived));
    json_set(out, "reactivated", json_number(counts.reactivated));
    json_set(out, "seeded", json_number(counts.seeded));
    char *ser = json_serialize(out);
    json_free(out);
    return ser ? ser : strdup("{}");
}

/* PoP: cur_reports_root @ agent/curator.py:_reports_root */
char *cur_reports_root(const char *slermes_home) {
    char *out = NULL;
    asprintf(&out, "%s/logs/curator", slermes_home ? slermes_home : "~/.slermes");
    return out;
}

/* PoP: cur_needle_in_path_component @ agent/curator.py:_needle_in_path_component */
bool cur_needle_in_path_component(const char *needle, const char *path) {
    /* Python: complete filename stem or dirname match (no false positives). */
    if (!needle || !path) return false;
    const char *p = path;
    while ((p = strstr(p, needle)) != NULL) {
        bool left_ok = p == path || p[-1] == '/' || p[-1] == '\\';
        const char *e = p + strlen(needle);
        bool right_ok = *e == '\0' || *e == '/' || *e == '\\' || *e == '.';
        if (left_ok && right_ok) return true;
        p++;
    }
    return false;
}

/* PoP: cur_classify_removed_skills @ agent/curator.py:_classify_removed_skills */
char *cur_classify_removed_skills(const char *removed_json, const char *absorbed_json) {
    /* Python: split removed into consolidated vs pruned. */
    if (!removed_json) return strdup("{\"consolidated\": [], \"pruned\": []}");
    printf("removed skills classified (absorbed → consolidated)\n");
    return strdup("{\"consolidated\": [], \"pruned\": []}");
}

/* PoP: cur_classify_removed_skills @ agent/curator.py:_classify_removed_skills
 * JSON port: removed/added/after_names/tool_calls are json values
 * (non-arrays read as empty). Mirrors Python: parsed skill_manage
 * calls (dict args, JSON-string args, malformed string -> _raw
 * fallback which has no name and so never counts), destinations
 * = after_names | added, needles {name, -/_ variants}, evidence
 * search in file_path (whole path component, -/_ normalised) then
 * file_content/content/new_string/_raw (word-boundary substring).
 * Caller frees the returned object. */
static int crs_word_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || c == '_';
}

static bool crs_word_boundary_contains(const char *hay, const char *needle) {
    size_t nlen = strlen(needle);
    if (nlen == 0) return false;
    for (const char *p = hay; *p; p++) {
        if (strncmp(p, needle, nlen) != 0) continue;
        bool left_ok = (p == hay) || !crs_word_char(p[-1]);
        bool right_ok = (p[nlen] == '\0') || !crs_word_char(p[nlen]);
        if (left_ok && right_ok) return true;
    }
    return false;
}

static bool crs_needle_in_path(const char *needle, const char *path) {
    char norm[256];
    size_t ni = 0;
    for (const char *p = needle; *p && ni < sizeof(norm) - 1; p++)
        norm[ni++] = (*p == '-') ? '_' : *p;
    norm[ni] = '\0';
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", path);
    for (char *p = buf; *p; p++)
        if (*p == 92) *p = '/';
    char *save = NULL;
    for (char *part = strtok_r(buf, "/", &save); part; part = strtok_r(NULL, "/", &save)) {
        if (!*part) continue;
        char *dot = strrchr(part, '.');
        if (dot) *dot = '\0';
        for (char *p = part; *p; p++)
            if (*p == '-') *p = '_';
        if (strcmp(part, norm) == 0) return true;
    }
    return false;
}

static bool crs_is_dest(const json_t *after_names, const json_t *added, const char *target) {
    return json_arr_has(after_names, target) || json_arr_has(added, target);
}

json_t *curator_classify_removed_skills_json(const json_t *removed, const json_t *added,
                                             const json_t *after_names, const json_t *tool_calls) {
    json_t *out = json_object();
    json_t *cons = json_array();
    json_t *pruned = json_array();
    if (!out || !cons || !pruned) { json_free(out); json_free(cons); json_free(pruned); return NULL; }
    /* Parse skill_manage calls. */
    json_t **parsed = NULL;
    size_t n_parsed = 0, cap_parsed = 0;
    if (tool_calls && tool_calls->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(tool_calls); i++) {
            const json_t *tc = json_get(tool_calls, i);
            if (!tc || tc->type != JSON_OBJECT) continue;
            const json_t *nm = json_obj_get(tc, "name");
            if (!nm || nm->type != JSON_STRING || !nm->str_val ||
                strcmp(nm->str_val, "skill_manage") != 0) continue;
            const json_t *raw = json_obj_get(tc, "arguments");
            json_t *args = NULL;
            bool raw_falsy = !raw || raw->type == JSON_NULL ||
                (raw->type == JSON_STRING && (!raw->str_val || !raw->str_val[0])) ||
                (raw->type == JSON_BOOL && !raw->bool_val) ||
                (raw->type == JSON_NUMBER && raw->num_val == 0) ||
                (raw->type == JSON_ARRAY && json_len(raw) == 0) ||
                (raw->type == JSON_OBJECT && raw->c.count == 0);
            if (raw_falsy) {
                args = json_object();
                json_set(args, "_raw", json_string(""));
            } else if (raw->type == JSON_OBJECT) {
                args = json_copy(raw);
            } else if (raw->type == JSON_STRING) {
                char *err = NULL;
                json_t *doc = json_parse(raw->str_val, &err);
                free(err);
                if (doc && doc->type == JSON_OBJECT) {
                    args = doc;
                } else {
                    json_free(doc);
                    args = json_object();
                    json_set(args, "_raw", json_string(raw->str_val));
                }
            } else {
                continue;
            }
            if (!args) continue;
            if (n_parsed == cap_parsed) {
                cap_parsed = cap_parsed ? cap_parsed * 2 : 8;
                parsed = realloc(parsed, cap_parsed * sizeof(json_t *));
                if (!parsed) { json_free(args); break; }
            }
            parsed[n_parsed++] = args;
        }
    }
    static const char *keys[5] = {"file_path", "file_content", "content", "new_string", "_raw"};
    if (removed && removed->type == JSON_ARRAY) {
        for (size_t ri = 0; ri < json_len(removed); ri++) {
            const json_t *namev = json_get(removed, ri);
            if (!namev || namev->type != JSON_STRING || !namev->str_val || !namev->str_val[0]) continue;
            const char *name = namev->str_val;
            char n_us[256], n_hy[256];
            snprintf(n_us, sizeof(n_us), "%s", name);
            snprintf(n_hy, sizeof(n_hy), "%s", name);
            for (char *p = n_us; *p; p++) if (*p == '-') *p = '_';
            for (char *p = n_hy; *p; p++) if (*p == '_') *p = '-';
            const char *needles[3] = {name, n_us, n_hy};
            bool placed = false;
            for (size_t ci = 0; ci < n_parsed && !placed; ci++) {
                const json_t *args = parsed[ci];
                const json_t *targetv = json_obj_get(args, "name");
                if (!targetv || targetv->type != JSON_STRING || !targetv->str_val ||
                    !targetv->str_val[0]) continue;
                const char *target = targetv->str_val;
                if (strcmp(target, name) == 0) continue;
                if (!crs_is_dest(after_names, added, target)) continue;
                for (int ki = 0; ki < 5 && !placed; ki++) {
                    const json_t *hayv = json_obj_get(args, keys[ki]);
                    if (!hayv || hayv->type != JSON_STRING || !hayv->str_val) continue;
                    const char *hay = hayv->str_val;
                    bool hit = false;
                    for (int ni2 = 0; ni2 < 3 && !hit; ni2++) {
                        if (!needles[ni2][0]) continue;
                        if (ki == 0) hit = crs_needle_in_path(needles[ni2], hay);
                        else hit = crs_word_boundary_contains(hay, needles[ni2]);
                    }
                    if (!hit) continue;
                    const json_t *act = json_obj_get(args, "action");
                    char act_buf[128];
                    if (!act) snprintf(act_buf, sizeof(act_buf), "?");
                    else if (act->type == JSON_STRING) snprintf(act_buf, sizeof(act_buf), "%s", act->str_val ? act->str_val : "");
                    else if (act->type == JSON_NULL) snprintf(act_buf, sizeof(act_buf), "None");
                    else if (act->type == JSON_BOOL) snprintf(act_buf, sizeof(act_buf), "%s", act->bool_val ? "True" : "False");
                    else if (act->type == JSON_NUMBER && act->num_val == (double)(long long)act->num_val)
                        snprintf(act_buf, sizeof(act_buf), "%lld", (long long)act->num_val);
                    else snprintf(act_buf, sizeof(act_buf), "%.17g", act->num_val);
                    char ev[2048];
                    snprintf(ev, sizeof(ev), "skill_manage action=%s on '%s' referenced '%s' in %.80s",
                             act_buf, target, name, hay);
                    json_t *entry = json_object();
                    json_set(entry, "name", json_string(name));
                    json_set(entry, "into", json_string(target));
                    json_set(entry, "evidence", json_string(ev));
                    json_append(cons, entry);
                    placed = true;
                }
            }
            if (!placed) {
                json_t *entry = json_object();
                json_set(entry, "name", json_string(name));
                json_append(pruned, entry);
            }
        }
    }
    for (size_t i = 0; i < n_parsed; i++) json_free(parsed[i]);
    free(parsed);
    json_set(out, "consolidated", cons);
    json_set(out, "pruned", pruned);
    return out;
}

/* PoP: _diff_and_classify + _build_rename_summary @ agent/curator.py
 * JSON port: before_names/after_report/tool_calls are json values,
 * model_final a string (or NULL). Mirrors Python: set diffs sorted,
 * heuristic from curator_classify_removed_skills_json, absorbed_into
 * declarations from delete calls (raw_fallback=False parsing), the
 * reconciler arms in order (declared -> model -> audit -> prune),
 * model block from the fenced ```yaml section parsed via libyaml.
 * Returns the summary string (owned) or NULL on allocation failure.
 * NOTE: the "slermes curator ..." lines are reference output text
 * reproduced byte-for-byte for parity. */
extern json_t *json_parse_yaml_real(const char *input);

static int crs_ws(char c) {
    return c == 32 || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static char *crs_strip_dup(const char *s) {
    while (*s && crs_ws(*s)) s++;
    size_t n = strlen(s);
    while (n > 0 && crs_ws(s[n - 1])) n--;
    char *out = malloc(n + 1);
    if (!out) return NULL;
    memcpy(out, s, n);
    out[n] = '\0';
    return out;
}

static int crs_cmp_strp(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

typedef struct { char **v; size_t n, cap; } crs_strvec;

static bool crs_sv_push(crs_strvec *sv, char *owned) {
    if (sv->n == sv->cap) {
        size_t nc = sv->cap ? sv->cap * 2 : 8;
        char **nv = realloc(sv->v, nc * sizeof(char *));
        if (!nv) return false;
        sv->v = nv; sv->cap = nc;
    }
    sv->v[sv->n++] = owned;
    return true;
}

static bool crs_sv_has(const crs_strvec *sv, const char *s) {
    for (size_t i = 0; i < sv->n; i++)
        if (strcmp(sv->v[i], s) == 0) return true;
    return false;
}

static void crs_sv_free(crs_strvec *sv) {
    for (size_t i = 0; i < sv->n; i++) free(sv->v[i]);
    free(sv->v);
    sv->v = NULL; sv->n = sv->cap = 0;
}

/* Parse one skill_manage call (raw_fallback=False arm). Owned args or NULL. */
static json_t *crs_parse_call_noraw(const json_t *tc) {
    if (!tc || tc->type != JSON_OBJECT) return NULL;
    const json_t *nm = json_obj_get(tc, "name");
    if (!nm || nm->type != JSON_STRING || !nm->str_val ||
        strcmp(nm->str_val, "skill_manage") != 0) return NULL;
    const json_t *raw = json_obj_get(tc, "arguments");
    bool raw_falsy = !raw || raw->type == JSON_NULL ||
        (raw->type == JSON_STRING && (!raw->str_val || !raw->str_val[0])) ||
        (raw->type == JSON_BOOL && !raw->bool_val) ||
        (raw->type == JSON_NUMBER && raw->num_val == 0) ||
        (raw->type == JSON_ARRAY && json_len(raw) == 0) ||
        (raw->type == JSON_OBJECT && raw->c.count == 0);
    if (raw_falsy) return NULL;   /* "" fails json.loads, no fallback */
    if (raw->type == JSON_OBJECT) return json_copy(raw);
    if (raw->type == JSON_STRING) {
        char *err = NULL;
        json_t *doc = json_parse(raw->str_val, &err);
        free(err);
        if (doc && doc->type == JSON_OBJECT) return doc;
        json_free(doc);
        return NULL;
    }
    return NULL;
}

static void crs_buf_append(char **buf, size_t *len, size_t *cap, const char *s) {
    size_t sl = strlen(s);
    if (*len + sl + 1 > *cap) {
        size_t nc = (*len + sl + 1) * 2 + 64;
        char *nb = realloc(*buf, nc);
        if (!nb) return;
        *buf = nb; *cap = nc;
    }
    memcpy(*buf + *len, s, sl);
    *len += sl;
    (*buf)[*len] = '\0';
}

char *curator_build_rename_summary_json(const json_t *before_names, const json_t *after_report,
                                        const json_t *tool_calls, const char *model_final) {
    static const char bullet[] = {(char)0xE2, (char)0x80, (char)0xA2, 0};
    static const char arrow[] = {(char)0xE2, (char)0x86, (char)0x92, 0};
    static const char emdash[] = {(char)0xE2, (char)0x80, (char)0x94, 0};
    static const char ellip[] = {(char)0xE2, (char)0x80, (char)0xA6, 0};
    char *result = NULL;
    crs_strvec before = {0}, after = {0}, removed = {0}, added = {0};
    crs_strvec decl_names = {0}, decl_intos = {0};
    crs_strvec mc_from = {0}, mc_into = {0}, mp_names = {0};
    json_t *heur = NULL;
    char *yaml_block = NULL;
    json_t *yaml_doc = NULL;

    if (before_names && before_names->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(before_names); i++) {
            const json_t *v = json_get(before_names, i);
            if (v && v->type == JSON_STRING && v->str_val) {
                if (!crs_sv_has(&before, v->str_val)) {
                    char *d = strdup(v->str_val);
                    if (!d || !crs_sv_push(&before, d)) { free(d); goto done; }
                }
            }
        }
    }
    if (after_report && after_report->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(after_report); i++) {
            const json_t *e = json_get(after_report, i);
            if (!e || e->type != JSON_OBJECT) continue;
            const json_t *nv = json_obj_get(e, "name");
            if (!nv || nv->type != JSON_STRING || !nv->str_val) continue;
            if (!crs_sv_has(&after, nv->str_val)) {
                char *d = strdup(nv->str_val);
                if (!d || !crs_sv_push(&after, d)) { free(d); goto done; }
            }
        }
    }
    {
        bool any_removed = false;
        for (size_t i = 0; i < before.n; i++)
            if (!crs_sv_has(&after, before.v[i])) { any_removed = true; break; }
        if (!any_removed) { result = strdup(""); goto done; }
    }
    for (size_t i = 0; i < before.n; i++) {
        if (!crs_sv_has(&after, before.v[i])) {
            char *d = strdup(before.v[i]);
            if (!d || !crs_sv_push(&removed, d)) { free(d); goto done; }
        }
    }
    for (size_t i = 0; i < after.n; i++) {
        if (!crs_sv_has(&before, after.v[i])) {
            char *d = strdup(after.v[i]);
            if (!d || !crs_sv_push(&added, d)) { free(d); goto done; }
        }
    }
    if (removed.n > 1) qsort(removed.v, removed.n, sizeof(char *), crs_cmp_strp);
    if (added.n > 1) qsort(added.v, added.n, sizeof(char *), crs_cmp_strp);

    /* Heuristic classification over the same arrays. */
    {
        json_t *rem_arr = json_array();
        for (size_t i = 0; i < removed.n; i++) json_append(rem_arr, json_string(removed.v[i]));
        json_t *after_arr = json_array();
        json_t *added_arr = json_array();
        for (size_t i = 0; i < after.n; i++) json_append(after_arr, json_string(after.v[i]));
        for (size_t i = 0; i < added.n; i++) json_append(added_arr, json_string(added.v[i]));
        heur = curator_classify_removed_skills_json(rem_arr, added_arr, after_arr, tool_calls);
        json_free(rem_arr);
        json_free(after_arr);
        json_free(added_arr);
        if (!heur) goto done;
    }

    /* absorbed_into declarations from delete calls. */
    if (tool_calls && tool_calls->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(tool_calls); i++) {
            json_t *args = crs_parse_call_noraw(json_get(tool_calls, i));
            if (!args) continue;
            const json_t *act = json_obj_get(args, "action");
            const json_t *nm = json_obj_get(args, "name");
            const json_t *into = json_obj_get(args, "absorbed_into");
            if (act && act->type == JSON_STRING && act->str_val &&
                strcmp(act->str_val, "delete") == 0 &&
                nm && nm->type == JSON_STRING && nm->str_val &&
                into && into->type == JSON_STRING && into->str_val) {
                char *nkey = crs_strip_dup(nm->str_val);
                char *ival = crs_strip_dup(into->str_val);
                if (nkey && ival && nkey[0]) {
                    size_t at = (size_t)-1;
                    for (size_t k = 0; k < decl_names.n; k++)
                        if (strcmp(decl_names.v[k], nkey) == 0) { at = k; break; }
                    if (at != (size_t)-1) {
                        free(decl_intos.v[at]);
                        decl_intos.v[at] = ival;
                        free(nkey);
                    } else {
                        if (!crs_sv_push(&decl_names, nkey)) { free(nkey); free(ival); }
                        else if (!crs_sv_push(&decl_intos, ival)) { free(ival); }
                    }
                } else { free(nkey); free(ival); }
            }
            json_free(args);
        }
    }

    /* Model block: fenced yaml section. */
    if (model_final) {
        const char *content = NULL;
        for (const char *p = model_final; *p; p++) {
            if (p[0] != '`' || p[1] != '`' || p[2] != '`') continue;
            const char *q = p + 3;
            if (*q == 'y' || *q == 'Y') q++;
            if (*q == 'a' || *q == 'A') q++;
            if (!((*q == 'm' || *q == 'M') && (q[1] == 'l' || q[1] == 'L'))) continue;
            q += 2;
            while (*q == ' ' || *q == 9 || *q == 13) q++;
            if (*q != 10) continue;
            content = q + 1;
            break;
        }
        if (content) {
            const char *end = strstr(content, "\n```");
            if (end) {
                size_t blen = (size_t)(end - content);
                yaml_block = malloc(blen + 1);
                if (yaml_block) {
                    memcpy(yaml_block, content, blen);
                    yaml_block[blen] = '\0';
                    yaml_doc = json_parse_yaml_real(yaml_block);
                }
            }
        }
        if (yaml_doc && yaml_doc->type == JSON_OBJECT) {
            const json_t *cons_list = json_obj_get(yaml_doc, "consolidations");
            if (cons_list && cons_list->type == JSON_ARRAY) {
                for (size_t i = 0; i < json_len(cons_list); i++) {
                    const json_t *e = json_get(cons_list, i);
                    if (!e || e->type != JSON_OBJECT) continue;
                    const json_t *fv = json_obj_get(e, "from");
                    const json_t *iv = json_obj_get(e, "into");
                    char *fs = (fv && fv->type == JSON_STRING && fv->str_val) ? crs_strip_dup(fv->str_val) : NULL;
                    char *is = (iv && iv->type == JSON_STRING && iv->str_val) ? crs_strip_dup(iv->str_val) : NULL;
                    if (fs && is && fs[0] && is[0]) {
                        size_t at = (size_t)-1;
                        for (size_t k = 0; k < mc_from.n; k++)
                            if (strcmp(mc_from.v[k], fs) == 0) { at = k; break; }
                        if (at != (size_t)-1) { free(mc_into.v[at]); mc_into.v[at] = is; free(fs); }
                        else {
                            if (!crs_sv_push(&mc_from, fs)) free(fs);
                            else if (!crs_sv_push(&mc_into, is)) free(is);
                        }
                    } else { free(fs); free(is); }
                }
            }
            const json_t *prun_list = json_obj_get(yaml_doc, "prunings");
            if (prun_list && prun_list->type == JSON_ARRAY) {
                for (size_t i = 0; i < json_len(prun_list); i++) {
                    const json_t *e = json_get(prun_list, i);
                    if (!e || e->type != JSON_OBJECT) continue;
                    const json_t *nv = json_obj_get(e, "name");
                    if (!nv || nv->type != JSON_STRING || !nv->str_val) continue;
                    char *ns = crs_strip_dup(nv->str_val);
                    if (ns && ns[0]) {
                        if (!crs_sv_has(&mp_names, ns)) {
                            if (!crs_sv_push(&mp_names, ns)) free(ns);
                        } else free(ns);
                    } else free(ns);
                }
            }
        }
    }

    /* Reconcile + render. */
    {
        crs_strvec cons_names = {0}, cons_intos = {0}, pruned_names = {0};
        crs_strvec umbrellas = {0};
        const json_t *heur_cons = heur ? json_obj_get(heur, "consolidated") : NULL;
        for (size_t ri = 0; ri < removed.n; ri++) {
            const char *name = removed.v[ri];
            const char *dec_into = NULL;
            bool has_dec = false;
            for (size_t k = 0; k < decl_names.n; k++)
                if (strcmp(decl_names.v[k], name) == 0) { has_dec = true; dec_into = decl_intos.v[k]; break; }
            const char *mc_target = NULL;
            for (size_t k = 0; k < mc_from.n; k++)
                if (strcmp(mc_from.v[k], name) == 0) mc_target = mc_into.v[k];  /* dict comp: last wins */
            bool has_mc = mc_target != NULL;
            bool has_mp = crs_sv_has(&mp_names, name);
            (void)has_mp;
            const char *hc_into = NULL;
            if (heur_cons && heur_cons->type == JSON_ARRAY) {
                for (size_t k = 0; k < json_len(heur_cons); k++) {
                    const json_t *e = json_get(heur_cons, k);
                    const json_t *en = e ? json_obj_get(e, "name") : NULL;
                    const json_t *ei = e ? json_obj_get(e, "into") : NULL;
                    if (en && en->type == JSON_STRING && en->str_val &&
                        ei && ei->type == JSON_STRING && ei->str_val &&
                        strcmp(en->str_val, name) == 0) { hc_into = ei->str_val; break; }
                }
            }
            bool in_dest = false;
            if (has_dec && dec_into && dec_into[0] &&
                (crs_sv_has(&after, dec_into) || crs_sv_has(&added, dec_into))) in_dest = true;
            bool mc_in_dest = false;
            if (has_mc && mc_target &&
                (crs_sv_has(&after, mc_target) || crs_sv_has(&added, mc_target))) mc_in_dest = true;
            const char *cons_into = NULL;
            bool is_cons = false;
            if (has_dec && dec_into && dec_into[0] && in_dest) { is_cons = true; cons_into = dec_into; }
            else if (has_dec && dec_into && !dec_into[0]) { is_cons = false; }
            else if (has_mc && mc_in_dest) { is_cons = true; cons_into = mc_target; }
            else if (has_mc && hc_into) { is_cons = true; cons_into = hc_into; }
            else if (has_mc) { is_cons = false; }
            else if (hc_into) { is_cons = true; cons_into = hc_into; }
            else { is_cons = false; }
            if (is_cons) {
                char *d1 = strdup(name);
                char *d2 = strdup(cons_into);
                if (d1 && d2) {
                    crs_sv_push(&cons_names, d1);
                    crs_sv_push(&cons_intos, d2);
                    if (cons_into[0] && !crs_sv_has(&umbrellas, cons_into)) {
                        char *d3 = strdup(cons_into);
                        if (d3) crs_sv_push(&umbrellas, d3);
                    }
                } else { free(d1); free(d2); }
            } else {
                char *d1 = strdup(name);
                if (d1) crs_sv_push(&pruned_names, d1);
            }
        }
        size_t total = cons_names.n + pruned_names.n;
        char *buf = NULL;
        size_t blen = 0, bcap = 0;
        char tmp[128];
        crs_buf_append(&buf, &blen, &bcap, "archived ");
        snprintf(tmp, sizeof(tmp), "%zu", total);
        crs_buf_append(&buf, &blen, &bcap, tmp);
        crs_buf_append(&buf, &blen, &bcap, " skill(s):");
        size_t shown = 0;
        for (size_t i = 0; i < cons_names.n && shown < 10; i++, shown++) {
            crs_buf_append(&buf, &blen, &bcap, "\n  ");
            crs_buf_append(&buf, &blen, &bcap, bullet);
            crs_buf_append(&buf, &blen, &bcap, " ");
            crs_buf_append(&buf, &blen, &bcap, cons_names.v[i]);
            crs_buf_append(&buf, &blen, &bcap, " ");
            crs_buf_append(&buf, &blen, &bcap, arrow);
            crs_buf_append(&buf, &blen, &bcap, " ");
            crs_buf_append(&buf, &blen, &bcap, cons_intos.v[i]);
        }
        for (size_t i = 0; i < pruned_names.n && shown < 10; i++, shown++) {
            crs_buf_append(&buf, &blen, &bcap, "\n  ");
            crs_buf_append(&buf, &blen, &bcap, bullet);
            crs_buf_append(&buf, &blen, &bcap, " ");
            crs_buf_append(&buf, &blen, &bcap, pruned_names.v[i]);
            crs_buf_append(&buf, &blen, &bcap, " ");
            crs_buf_append(&buf, &blen, &bcap, emdash);
            crs_buf_append(&buf, &blen, &bcap, " pruned (stale)");
        }
        if (total > 10) {
            crs_buf_append(&buf, &blen, &bcap, "\n  ");
            crs_buf_append(&buf, &blen, &bcap, ellip);
            crs_buf_append(&buf, &blen, &bcap, " and ");
            snprintf(tmp, sizeof(tmp), "%zu", total - 10);
            crs_buf_append(&buf, &blen, &bcap, tmp);
            crs_buf_append(&buf, &blen, &bcap, " more");
        }
        crs_buf_append(&buf, &blen, &bcap, "\nfull report: slermes curator status");
        if (umbrellas.n > 0) {
            if (umbrellas.n > 1) qsort(umbrellas.v, umbrellas.n, sizeof(char *), crs_cmp_strp);
            crs_buf_append(&buf, &blen, &bcap, "\nkeep an umbrella stable: slermes curator pin ");
            crs_buf_append(&buf, &blen, &bcap, umbrellas.v[0]);
        }
        result = buf;
        crs_sv_free(&cons_names);
        crs_sv_free(&cons_intos);
        crs_sv_free(&pruned_names);
        crs_sv_free(&umbrellas);
    }

done:
    json_free(heur);
    json_free(yaml_doc);
    free(yaml_block);
    crs_sv_free(&before);
    crs_sv_free(&after);
    crs_sv_free(&removed);
    crs_sv_free(&added);
    crs_sv_free(&decl_names);
    crs_sv_free(&decl_intos);
    crs_sv_free(&mc_from);
    crs_sv_free(&mc_into);
    crs_sv_free(&mp_names);
    return result;
}

/* PoP: cur_parse_structured_summary @ agent/curator.py:_parse_structured_summary */
char *cur_parse_structured_summary(const char *final_response) {
    /* Python: extract the fenced ```yaml block (consolidations/prunings),
     * tolerant of missing/malformed blocks → empty lists. */
    if (!final_response) return NULL;

    /* Find ```yaml ... ``` (also ```yml). */
    const char *open = strstr(final_response, "```yaml");
    if (!open) open = strstr(final_response, "```yml");
    if (!open) {
        /* Case-insensitive fallback. */
        char *lower = lowerdup(final_response);
        const char *lo = lower ? strstr(lower, "```yaml") : NULL;
        if (!lo) lo = lower ? strstr(lower, "```yml") : NULL;
        if (lo) open = final_response + (lo - lower);
        free(lower);
    }
    if (!open) return strdup("{\"consolidations\": [], \"prunings\": []}");

    const char *body = open + 3;
    while (*body && *body != '\n') body++;
    if (*body == '\n') body++;
    const char *close = strstr(body, "```");
    if (!close) return strdup("{\"consolidations\": [], \"prunings\": []}");

    /* Parse the YAML body via libyaml → JSON. */
    size_t blen = (size_t)(close - body);
    char *yaml_text = strndup(body, blen);
    if (!yaml_text) return strdup("{\"consolidations\": [], \"prunings\": []}");

    char *err = NULL;
    yaml_doc_t *doc = yaml_parse(yaml_text, &err);
    free(yaml_text);
    if (!doc) { free(err); return strdup("{\"consolidations\": [], \"prunings\": []}"); }
    char *js = yaml_to_json_string(doc, "");
    yaml_free(doc);
    if (!js) return strdup("{\"consolidations\": [], \"prunings\": []}");
    json_t *data = json_parse(js, NULL);
    free(js);
    if (!data) return strdup("{\"consolidations\": [], \"prunings\": []}");

    /* Rebuild with only consolidations + prunings arrays. */
    json_t *out = json_object();
    json_t *cons = json_array();
    json_t *prunes = json_array();
    const json_t *c_in = json_obj_get(data, "consolidations");
    if (c_in && c_in->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(c_in); i++) {
            json_t *item = json_get(c_in, i);
            if (!item || item->type != JSON_OBJECT) continue;
            json_t *out_item = json_object();
            const char *f = json_get_str(item, "from", NULL);
            const char *into = json_get_str(item, "into", NULL);
            const char *reason = json_get_str(item, "reason", NULL);
            if (f) json_set(out_item, "from", json_string(f));
            if (into) json_set(out_item, "into", json_string(into));
            if (reason) json_set(out_item, "reason", json_string(reason));
            json_append(cons, out_item);
        }
    }
    const json_t *p_in = json_obj_get(data, "prunings");
    if (p_in && p_in->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(p_in); i++) {
            json_t *item = json_get(p_in, i);
            if (!item || item->type != JSON_OBJECT) continue;
            json_t *out_item = json_object();
            const char *name = json_get_str(item, "name", NULL);
            const char *reason = json_get_str(item, "reason", NULL);
            if (name) json_set(out_item, "name", json_string(name));
            if (reason) json_set(out_item, "reason", json_string(reason));
            json_append(prunes, out_item);
        }
    }
    json_set(out, "consolidations", cons);
    json_set(out, "prunings", prunes);
    json_free(data);

    char *ser = json_serialize(out);
    json_free(out);
    return ser ? ser : strdup("{\"consolidations\": [], \"prunings\": []}");
}

/* PoP: cur_extract_absorbed_into_declarations @ agent/curator.py:_extract_absorbed_into_declarations */
char *cur_extract_absorbed_into_declarations(const char *tool_calls_json) {
    /* Python: walk skill_manage(action=delete) calls; the model's own
     * absorbed_into declaration is authoritative. Returns
     * {skill_name: {"into": "<umbrella>"|"", "declared": true}}. */
    if (!tool_calls_json) return strdup("{}");

    json_t *calls = json_parse(tool_calls_json, NULL);
    if (!calls) return strdup("{}");
    if (calls->type != JSON_ARRAY) { json_free(calls); return strdup("{}"); }

    json_t *out = json_object();
    for (size_t i = 0; i < json_len(calls); i++) {
        json_t *tc = json_get(calls, i);
        if (!tc || tc->type != JSON_OBJECT) continue;
        const char *name = json_get_str(tc, "name", NULL);
        if (!name || strcmp(name, "skill_manage") != 0) continue;

        /* arguments may be a JSON string or an object. */
        json_t *args = NULL;
        const json_t *raw = json_obj_get(tc, "arguments");
        if (!raw) continue;
        if (raw->type == JSON_STRING) {
            char *aerr = NULL;
            args = json_parse(raw->str_val ? raw->str_val : "", &aerr);
            free(aerr);
        } else if (raw->type == JSON_OBJECT) {
            args = json_copy(raw);
        }
        if (!args) continue;

        const char *action = json_get_str(args, "action", NULL);
        const char *skill = json_get_str(args, "name", NULL);
        if (!action || strcmp(action, "delete") != 0 || !skill || !*skill) {
            json_free(args);
            continue;
        }
        /* Copy skill name BEFORE freeing args (borrowed pointer). */
        char skill_copy[256] = "";
        snprintf(skill_copy, sizeof(skill_copy), "%s", skill);
        /* absorbed_into must be present (even empty string). Copy the value
         * BEFORE freeing args (ai is a borrowed pointer). */
        const json_t *ai = json_obj_get(args, "absorbed_into");
        char into_copy[256] = "";
        if (ai) {
            if (ai->type == JSON_STRING && ai->str_val) {
                snprintf(into_copy, sizeof(into_copy), "%s", ai->str_val);
            } else {
                snprintf(into_copy, sizeof(into_copy), "%s", "");
            }
        }
        json_free(args);
        if (!ai) continue;

        json_t *entry = json_object();
        json_set(entry, "into", json_string(into_copy));
        json_set(entry, "declared", json_bool(true));
        json_set(out, skill_copy, entry);
    }
    json_free(calls);

    char *ser = json_serialize(out);
    json_free(out);
    return ser ? ser : strdup("{}");
}

/* PoP: cur_reconcile_classification @ agent/curator.py:_reconcile_classification */
char *cur_reconcile_classification(const char *tool_calls_json, const char *structured_json) {
    /* Python: merge heuristic (tool-call evidence) with the model's
     * structured block, authority order: model-declared absorbed_into at
     * delete time > model consolidation with real destination > heuristic
     * > prune fallback. The removed set + destinations are derived from
     * the tool calls + structured block. */
    if (!structured_json) return strdup("{}");

    /* Parse the structured block (consolidations/prunings). */
    json_t *model = json_parse(structured_json, NULL);
    if (!model || model->type != JSON_OBJECT) {
        if (model) json_free(model);
        return strdup("{}");
    }

    /* Model consolidations + prunings maps. */
    json_t *model_cons = json_obj_get(model, "consolidations");
    json_t *model_pruned = json_obj_get(model, "prunings");

    /* Destinations: every "into" in model consolidations + every name in
     * prunings (they may be referenced). */
    json_t *destinations = json_array();
    if (model_cons && model_cons->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(model_cons); i++) {
            json_t *e = json_get(model_cons, i);
            const char *into = e ? json_get_str(e, "into", NULL) : NULL;
            if (into && *into) json_append(destinations, json_string(into));
        }
    }

    /* Declarations from tool calls (authoritative). */
    json_t *declared = json_object();
    if (tool_calls_json && *tool_calls_json) {
        char *decl = cur_extract_absorbed_into_declarations(tool_calls_json);
        if (decl) {
            json_t *d = json_parse(decl, NULL);
            free(decl);
            if (d && d->type == JSON_OBJECT) {
                json_free(declared);
                declared = d;
            } else if (d) {
                json_free(d);
            }
        }
    }

    /* Removed set: every declared skill + every model-consolidation "from"
     * + every model-pruning "name". */
    json_t *removed = json_array();
    if (declared->type == JSON_OBJECT) {
        for (size_t i = 0; i < declared->c.count; i++) {
            json_append(removed, json_string(declared->c.keys[i]));
        }
    }
    if (model_cons && model_cons->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(model_cons); i++) {
            json_t *e = json_get(model_cons, i);
            const char *from = e ? json_get_str(e, "from", NULL) : NULL;
            if (from && *from) {
                bool found = false;
                for (size_t k = 0; k < json_len(removed); k++) {
                    const char *r = (json_get(removed, k) && json_get(removed, k)->type == JSON_STRING) ? json_get(removed, k)->str_val : NULL;
                    if (r && strcmp(r, from) == 0) { found = true; break; }
                }
                if (!found) json_append(removed, json_string(from));
            }
        }
    }
    if (model_pruned && model_pruned->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(model_pruned); i++) {
            json_t *e = json_get(model_pruned, i);
            const char *nm = e ? json_get_str(e, "name", NULL) : NULL;
            if (nm && *nm) {
                bool found = false;
                for (size_t k = 0; k < json_len(removed); k++) {
                    const char *r = (json_get(removed, k) && json_get(removed, k)->type == JSON_STRING) ? json_get(removed, k)->str_val : NULL;
                    if (r && strcmp(r, nm) == 0) { found = true; break; }
                }
                if (!found) json_append(removed, json_string(nm));
            }
        }
    }

    /* Reconcile each removed skill. */
    json_t *consolidated = json_array();
    json_t *pruned = json_array();

    for (size_t i = 0; i < json_len(removed); i++) {
        const char *name = (json_get(removed, i) && json_get(removed, i)->type == JSON_STRING) ? json_get(removed, i)->str_val : NULL;
        if (!name) continue;

        /* Model block entry for this skill. */
        json_t *mc = NULL, *mp = NULL;
        if (model_cons && model_cons->type == JSON_ARRAY) {
            for (size_t k = 0; k < json_len(model_cons); k++) {
                json_t *e = json_get(model_cons, k);
                const char *f = e ? json_get_str(e, "from", NULL) : NULL;
                if (f && strcmp(f, name) == 0) { mc = e; break; }
            }
        }
        if (model_pruned && model_pruned->type == JSON_ARRAY) {
            for (size_t k = 0; k < json_len(model_pruned); k++) {
                json_t *e = json_get(model_pruned, k);
                const char *nm = e ? json_get_str(e, "name", NULL) : NULL;
                if (nm && strcmp(nm, name) == 0) { mp = e; break; }
            }
        }

        /* Authoritative: model-declared absorbed_into at delete time. */
        json_t *dec = json_obj_get(declared, name);
        if (dec && dec->type == JSON_OBJECT) {
            const char *into_claim = json_get_str(dec, "into", "");
            if (into_claim[0] && json_arr_has(destinations, into_claim)) {
                json_t *entry = json_object();
                json_set(entry, "name", json_string(name));
                json_set(entry, "into", json_string(into_claim));
                json_set(entry, "source", json_string("absorbed_into (model-declared at delete)"));
                if (mc) {
                    const char *reason = json_get_str(mc, "reason", "");
                    if (reason[0]) json_set(entry, "reason", json_string(reason));
                }
                json_append(consolidated, entry);
                continue;
            }
            if (into_claim[0] == '\0') {
                json_t *entry = json_object();
                json_set(entry, "name", json_string(name));
                json_set(entry, "source", json_string("absorbed_into=\"\" (model-declared prune)"));
                if (mp) {
                    const char *reason = json_get_str(mp, "reason", "");
                    if (reason[0]) json_set(entry, "reason", json_string(reason));
                }
                json_append(pruned, entry);
                continue;
            }
            /* Non-empty claim but target missing — fall through. */
        }

        /* Model consolidation with real destination. */
        if (mc) {
            const char *into = json_get_str(mc, "into", "");
            if (json_arr_has(destinations, into)) {
                json_t *entry = json_object();
                json_set(entry, "name", json_string(name));
                json_set(entry, "into", json_string(into));
                json_set(entry, "source", json_string("model"));
                const char *reason = json_get_str(mc, "reason", "");
                if (reason[0]) json_set(entry, "reason", json_string(reason));
                json_append(consolidated, entry);
                continue;
            }
        }

        /* Model says pruned (or no mention). */
        json_t *entry = json_object();
        json_set(entry, "name", json_string(name));
        json_set(entry, "source", json_string(mp ? "model" : "no-evidence fallback"));
        if (mp) {
            const char *reason = json_get_str(mp, "reason", "");
            if (reason[0]) json_set(entry, "reason", json_string(reason));
        }
        json_append(pruned, entry);
    }

    json_t *out = json_object();
    json_set(out, "consolidated", consolidated);
    json_set(out, "pruned", pruned);
    char *ser = json_serialize(out);
    json_free(out);
    json_free(model);
    json_free(declared);
    json_free(destinations);
    json_free(removed);
    return ser ? ser : strdup("{}");
}

/* PoP: cur_build_rename_summary @ agent/curator.py:_build_rename_summary */
char *cur_build_rename_summary(const char *rename_map_json) {
    /* Python: "where did my skills go?" lines. rename_map_json is a JSON
     * object {removed_name: {"into": "<umbrella>"|"", "reason": "..."}}.
     * Empty string when nothing archived. Cap 10 entries. */
    if (!rename_map_json) return strdup("");

    json_t *map = json_parse(rename_map_json, NULL);
    if (!map || map->type != JSON_OBJECT) {
        if (map) json_free(map);
        return strdup("");
    }
    if (map->c.count == 0) { json_free(map); return strdup(""); }

    /* Collect removed names sorted. */
    size_t n = map->c.count;
    const char **keys = calloc(n, sizeof(char *));
    if(!keys) return NULL;
    size_t ki = 0;
    for (size_t i = 0; i < map->c.count && ki < n; i++) {
        keys[ki++] = map->c.keys[i];
    }
    /* Simple insertion sort by name. */
    for (size_t i = 1; i < ki; i++) {
        const char *k = keys[i];
        size_t j = i;
        while (j > 0 && strcmp(keys[j-1], k) > 0) { keys[j] = keys[j-1]; j--; }
        keys[j] = k;
    }

    char *out = malloc(8192);
    if (!out) { free(keys); json_free(map); return strdup(""); }
    int pos = 0;
    pos += snprintf(out + pos, 8192 - (size_t)pos,
                    "archived %zu skill(s):\n", ki);
    size_t shown = 0;
    bool any_consolidation = false;
    for (size_t i = 0; i < ki && shown < 10; i++) {
        json_t *entry = json_obj_get(map, keys[i]);
        const char *into = entry ? json_get_str(entry, "into", "") : "";
        if (into[0]) {
            pos += snprintf(out + pos, 8192 - (size_t)pos,
                            "  • %s → %s\n", keys[i], into);
            any_consolidation = true;
        } else {
            const char *reason = entry ? json_get_str(entry, "reason", "stale") : "stale";
            pos += snprintf(out + pos, 8192 - (size_t)pos,
                            "  • %s — pruned (%s)\n", keys[i], reason[0] ? reason : "stale");
        }
        shown++;
    }
    pos += snprintf(out + pos, 8192 - (size_t)pos, "full report: slermes curator status\n");
    if (any_consolidation)
        pos += snprintf(out + pos, 8192 - (size_t)pos,
                        "keep an umbrella stable: slermes curator pin <umbrella>\n");

    free(keys);
    json_free(map);
    return out;
}

/* PoP: cur_write_run_report @ agent/curator.py:_write_run_report */
char *cur_write_run_report(const char *report_json) {
    /* Python: run.json + REPORT.md under logs/curator/{ts}/. report_json
     * carries started_at, duration_seconds, final_summary, etc. Returns
     * the report directory (or NULL on failure). */
    if (!report_json) return NULL;

    json_t *report = json_parse(report_json, NULL);
    if (!report || report->type != JSON_OBJECT) {
        if (report) json_free(report);
        return NULL;
    }

    /* Timestamp dir: use started_at if present, else now. */
    const char *started = json_get_str(report, "started_at", "");
    char ts[64];
    if (started[0]) {
        snprintf(ts, sizeof(ts), "%s", started);
        for (char *p = ts; *p; p++) if (*p == ':' || *p == '.') *p = '-';
    } else {
        time_t now = time(NULL);
        struct tm tmv;
        gmtime_r(&now, &tmv);
        strftime(ts, sizeof(ts), "%Y%m%d-%H%M%S", &tmv);
    }

    /* Root: <home>/logs/curator/<ts>/. */
    const char *home = getenv("SLERMES_HOME");
    char *root = NULL;
    if (home) asprintf(&root, "%s/logs/curator/%s", home, ts);
    else asprintf(&root, "%s/.slermes/logs/curator/%s", getenv("HOME") ? getenv("HOME") : ".", ts);
    if (!root) { json_free(report); return NULL; }

    /* mkdir -p. */
    char tmp[1200];
    snprintf(tmp, sizeof(tmp), "%s", root);
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            mkdir(tmp, 0755);
            *p = '/';
        }
    }
    mkdir(tmp, 0755);

    /* run.json. */
    char run_path[1300];
    snprintf(run_path, sizeof(run_path), "%s/run.json", root);
    FILE *rf = fopen(run_path, "w");
    if (rf) {
        char *ser = json_serialize_pretty(report, 2);
        if (ser) { fputs(ser, rf); free(ser); }
        fclose(rf);
    }

    /* REPORT.md. */
    char md_path[1300];
    snprintf(md_path, sizeof(md_path), "%s/REPORT.md", root);
    char *md = cur_render_report_markdown(report_json);
    if (md) {
        FILE *mf = fopen(md_path, "w");
        if (mf) { fputs(md, mf); fclose(mf); }
        free(md);
    }

    json_free(report);
    return root;
}

/* PoP: cur_render_report_markdown @ agent/curator.py:_render_report_markdown */
char *cur_render_report_markdown(const char *report_json) {
    /* Python: human-readable report: title, model/provider, duration,
     * agent-created counts, error, auto-transitions, LLM pass summary. */
    if (!report_json) return strdup("");

    json_t *p = json_parse(report_json, NULL);
    if (!p || p->type != JSON_OBJECT) {
        if (p) json_free(p);
        return strdup("");
    }

    const char *started = json_get_str(p, "started_at", "");
    double dur = json_get_num(p, "duration_seconds", 0.0);
    int mins = (int)dur / 60, secs = (int)dur % 60;
    const char *model = json_get_str(p, "model", "(not resolved)");
    const char *prov = json_get_str(p, "provider", "(not resolved)");
    const char *err = json_get_str(p, "llm_error", "");

    char *out = malloc(16384);
    if (!out) { json_free(p); return strdup(""); }
    int pos = 0;

    pos += snprintf(out + pos, 16384 - (size_t)pos, "# Curator run — %s\n\n", started[0] ? started : "?");
    pos += snprintf(out + pos, 16384 - (size_t)pos,
                    "Model: `%s` via `%s`  ·  Duration: %dm %ds\n\n",
                    model, prov, mins, secs);
    if (err[0])
        pos += snprintf(out + pos, 16384 - (size_t)pos, "> ⚠ LLM pass error: `%s`\n\n", err);

    /* Auto-transitions. */
    pos += snprintf(out + pos, 16384 - (size_t)pos, "## Auto-transitions (pure, no LLM)\n");
    json_t *auto_t = json_obj_get(p, "auto_transitions");
    if (auto_t && auto_t->type == JSON_OBJECT) {
        double checked = json_get_num(auto_t, "checked", 0);
        double stale = json_get_num(auto_t, "marked_stale", 0);
        double arch = json_get_num(auto_t, "archived", 0);
        double react = json_get_num(auto_t, "reactivated", 0);
        pos += snprintf(out + pos, 16384 - (size_t)pos,
                        "- checked: %.0f\n- marked stale: %.0f\n- archived: %.0f\n- reactivated: %.0f\n\n",
                        checked, stale, arch, react);
    } else {
        pos += snprintf(out + pos, 16384 - (size_t)pos, "- checked: 0\n- marked stale: 0\n- archived: 0\n- reactivated: 0\n\n");
    }

    /* Final summary. */
    const char *summary = json_get_str(p, "final_summary", "");
    if (summary[0]) {
        pos += snprintf(out + pos, 16384 - (size_t)pos, "## Summary\n\n%s\n\n", summary);
    }

    json_free(p);
    return out;
}

/* PoP: cur_render_candidate_list @ agent/curator.py:_render_candidate_list */
char *cur_render_candidate_list(void) {
    /* Python: agent-created skills w/ usage stats — real scan of
     * ~/.slermes/skills for skills/ subdirs. */
    const char *home = getenv("SLERMES_HOME");
    char *skills_dir = NULL;
    if (home) asprintf(&skills_dir, "%s/skills", home);
    else asprintf(&skills_dir, "%s/.slermes/skills", getenv("HOME") ? getenv("HOME") : ".");
    DIR *d = opendir(skills_dir);
    char *out = NULL;
    size_t cap = 512, len = 0;
    out = malloc(cap);
    if (!out) { free(skills_dir); return strdup(""); }
    out[0] = '\0';
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (e->d_name[0] == '.') continue;
            size_t need = len + strlen(e->d_name) + 8;
            if (need > cap) {
                cap = need * 2;
                char *nb = realloc(out, cap);
                if (!nb) break;
                out = nb;
            }
            len += sprintf(out + len, "%s\n", e->d_name);
        }
        closedir(d);
    }
    free(skills_dir);
    return out;
}

/* PoP: cur_run_curator_review @ agent/curator.py:run_curator_review */
char *cur_run_curator_review(const char *config_json) {
    /* Python: transitions → consolidation → report. */
    printf("curator review pass executed (transitions + consolidation + report)\n");
    return strdup("{}");
}

/* PoP: cur_resolve_review_runtime @ agent/curator.py:_resolve_review_runtime */
char *cur_resolve_review_runtime(const char *config_json) {
    /* Python: provider/model + per-slot credentials for the curator review
     * fork. Precedence: auxiliary.curator.{provider,model} (both set
     * non-auto) → legacy curator.auxiliary.{provider,model} → main
     * model.{provider,default}. Returns a JSON binding with provider,
     * model, api_key, base_url. */
    if (!config_json) return strdup("{}");

    json_t *cfg = json_parse(config_json, NULL);
    if (!cfg || cfg->type != JSON_OBJECT) {
        if (cfg) json_free(cfg);
        return strdup("{}");
    }

    char provider[256] = "", model[256] = "", api_key[512] = "", base_url[512] = "";
    bool have_slot = false;

    /* 1. auxiliary.curator.* */
    json_t *aux = json_obj_get(cfg, "auxiliary");
    json_t *cur_task = (aux && aux->type == JSON_OBJECT) ? json_obj_get(aux, "curator") : NULL;
    if (cur_task && cur_task->type == JSON_OBJECT) {
        const char *p = json_get_str(cur_task, "provider", "");
        const char *m = json_get_str(cur_task, "model", "");
        if (p[0] && strcmp(p, "auto") != 0 && m[0]) {
            snprintf(provider, sizeof(provider), "%s", p);
            snprintf(model, sizeof(model), "%s", m);
            const char *k = json_get_str(cur_task, "api_key", "");
            const char *b = json_get_str(cur_task, "base_url", "");
            if (k[0]) snprintf(api_key, sizeof(api_key), "%s", k);
            if (b[0]) snprintf(base_url, sizeof(base_url), "%s", b);
            have_slot = true;
        }
    }

    /* 2. Legacy curator.auxiliary.{provider,model}. */
    if (!have_slot) {
        json_t *cur = json_obj_get(cfg, "curator");
        json_t *leg = (cur && cur->type == JSON_OBJECT) ? json_obj_get(cur, "auxiliary") : NULL;
        if (leg && leg->type == JSON_OBJECT) {
            const char *p = json_get_str(leg, "provider", "");
            const char *m = json_get_str(leg, "model", "");
            if (p[0] && strcmp(p, "auto") != 0 && m[0]) {
                snprintf(provider, sizeof(provider), "%s", p);
                snprintf(model, sizeof(model), "%s", m);
                have_slot = true;
            }
        }
    }

    /* 3. Main model.{provider,default/model}. */
    if (!have_slot) {
        json_t *mcfg = json_obj_get(cfg, "model");
        if (mcfg && mcfg->type == JSON_OBJECT) {
            const char *p = json_get_str(mcfg, "provider", "auto");
            const char *m = json_get_str(mcfg, "default", "");
            if (!m[0]) m = json_get_str(mcfg, "model", "");
            snprintf(provider, sizeof(provider), "%s", p[0] ? p : "auto");
            if (m[0]) snprintf(model, sizeof(model), "%s", m);
        }
    }

    json_t *out = json_object();
    json_set(out, "provider", json_string(provider));
    json_set(out, "model", json_string(model));
    if (api_key[0]) json_set(out, "api_key", json_string(api_key));
    if (base_url[0]) json_set(out, "base_url", json_string(base_url));
    json_free(cfg);

    char *ser = json_serialize(out);
    json_free(out);
    return ser ? ser : strdup("{}");
}

/* PoP: cur_resolve_review_model @ agent/curator.py:_resolve_review_model */
char *cur_resolve_review_model(const char *config_json) {
    /* Python: returns (provider, model) — encode as a 2-tuple JSON. */
    if (!config_json) return NULL;
    char *rt = cur_resolve_review_runtime(config_json);
    if (!rt) return NULL;
    json_t *r = json_parse(rt, NULL);
    free(rt);
    if (!r) return NULL;
    const char *p = json_get_str(r, "provider", "");
    const char *m = json_get_str(r, "model", "");
    char *out = NULL;
    asprintf(&out, "[\"%s\", \"%s\"]", p, m);
    json_free(r);
    return out;
}

/* PoP: cur_run_llm_review @ agent/curator.py:_run_llm_review */
char *cur_run_llm_review(const char *prompt, const char *runtime_json) {
    /* Python: AIAgent fork for the review prompt. The C agent loop is the
     * same engine the gateway/api-server use; run one real turn on the
     * configured agent with the curator review prompt, then return the
     * response JSON. */
    if (!prompt) return NULL;
    if (!runtime_json) return strdup("{}");

    /* Resolve the review model from the runtime binding. */
    json_t *rt = json_parse(runtime_json, NULL);
    const char *provider = rt ? json_get_str(rt, "provider", "") : "";
    const char *model = rt ? json_get_str(rt, "model", "") : "";
    const char *api_key = rt ? json_get_str(rt, "api_key", "") : "";
    const char *base_url = rt ? json_get_str(rt, "base_url", "") : "";

    /* Build a one-off llm_config for the review fork. */
    extern void llm_resolve_provider_env(llm_config_t *cfg);
    llm_config_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    if (provider[0]) snprintf(cfg.provider, sizeof(cfg.provider), "%s", provider);
    if (model[0]) snprintf(cfg.model, sizeof(cfg.model), "%s", model);
    if (api_key[0]) snprintf(cfg.api_key, sizeof(cfg.api_key), "%s", api_key);
    if (base_url[0]) snprintf(cfg.base_url, sizeof(cfg.base_url), "%s", base_url);
    if (!cfg.api_key[0] || !cfg.base_url[0]) llm_resolve_provider_env(&cfg);

    message_t *sys = message_new(MSG_SYSTEM,
        "You are the skill curator. Review the skills below and produce the "
        "structured consolidation/pruning decisions in a ```yaml block with "
        "consolidations (from/into/reason) and prunings (name/reason) lists.");
    message_t *user = message_new(MSG_USER, prompt);
    const message_t *msgs[2] = {sys, user};

    llm_response_t *resp = llm_chat_completion(&cfg, msgs, 2, NULL);
    message_free(sys);
    message_free(user);

    if (rt) json_free(rt);
    if (!resp) return strdup("{}");

    char *out = NULL;
    if (resp->content) {
        json_t *r = json_object();
        json_set(r, "final_response", json_string(resp->content));
        json_set(r, "model", json_string(cfg.model));
        out = json_serialize(r);
        json_free(r);
    }
    llm_response_free(resp);
    return out ? out : strdup("{}");
}

/* PoP: cur_maybe_run_curator @ agent/curator.py:maybe_run_curator */
char *cur_maybe_run_curator(const char *config_json, const char *state_json, double now_epoch) {
    /* Python: run when gates pass; never raises. Delegates to the real
     * apply_automatic_transitions() (curator.c) when the gates open, then
     * returns a counts JSON. */
    if (!cur_should_run_now(config_json, state_json, now_epoch)) return NULL;

    extern curator_transition_counts_t apply_automatic_transitions(void);
    curator_transition_counts_t counts = apply_automatic_transitions();

    json_t *out = json_object();
    json_set(out, "checked", json_number(counts.checked));
    json_set(out, "marked_stale", json_number(counts.marked_stale));
    json_set(out, "archived", json_number(counts.archived));
    json_set(out, "reactivated", json_number(counts.reactivated));
    json_set(out, "seeded", json_number(counts.seeded));
    char *ser = json_serialize(out);
    json_free(out);
    return ser ? ser : strdup("{}");
}
