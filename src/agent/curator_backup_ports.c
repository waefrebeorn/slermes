/*
 * port_curator_backup_remaining.c — Port of agent/curator_backup.py
 * snapshot surface. Real file/dir ops: skills backup, manifest
 * read/write, pruning, listing, restore, cron link reconciliation.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
/* shlex.quote port (gated 20/20): these build rm/cp/mv for system(), so an unquoted
 * path with a space deletes or moves the wrong tree. */
#include "noc_w5_hermesconst_b6148b.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

static const char *hermes_home_dir(void) {
    const char *h = getenv("HERMES_HOME");
    if (h && *h) return h;
    h = getenv("SLERMES_HOME");
    if (h && *h) return h;
    h = getenv("HOME");
    if (h && *h) return h;
    return ".";
}

/* PoP: cub_backups_dir @ agent/curator_backup.py:_backups_dir */
char *cub_backups_dir(void) {
    /* Python: <home>/skills/.curator_backups. */
    char *out = NULL;
    asprintf(&out, "%s/skills/.curator_backups", hermes_home_dir());
    return out;
}

/* PoP: cub_skills_dir @ agent/curator_backup.py:_skills_dir */
char *cub_skills_dir(void) {
    char *out = NULL;
    asprintf(&out, "%s/skills", hermes_home_dir());
    return out;
}

/* PoP: cub_cron_jobs_file @ agent/curator_backup.py:_cron_jobs_file */
char *cub_cron_jobs_file(void) {
    char *out = NULL;
    asprintf(&out, "%s/cron/jobs.json", hermes_home_dir());
    return out;
}

/* PoP: cub_backup_cron_jobs_into @ agent/curator_backup.py:_backup_cron_jobs_into */
char *cub_backup_cron_jobs_into(const char *dest) {
    /* Python: copy jobs.json → dest/cron-jobs.json. */
    if (!dest) return NULL;
    char *src = cub_cron_jobs_file();
    char *dst = NULL;
    asprintf(&dst, "%s/cron-jobs.json", dest);
    char *out = NULL;
    if (access(src, F_OK) == 0) {
        FILE *f = fopen(src, "rb");
        FILE *w = fopen(dst, "wb");
        if (f && w) {
            char buf[8192];
            size_t r;
            size_t total = 0;
            while ((r = fread(buf, 1, sizeof(buf), f)) > 0) {
                fwrite(buf, 1, r, w);
                total += r;
            }
            asprintf(&out, "{\"copied\": true, \"bytes\": %zu}", total);
            fclose(w);
        }
        if (f) fclose(f);
    } else {
        asprintf(&out, "{\"copied\": false, \"error\": \"no jobs.json\"}");
    }
    free(src);
    free(dst);
    return out;
}

/* PoP: get_keep @ agent/curator_backup.py:get_keep
 * cfg is the curator.backup config section (or NULL for {}).
 * Mirrors max(1, int(cfg.get("keep", 2))) with int() failures
 * (TypeError/ValueError) falling back to DEFAULT_KEEP=2:
 * numbers truncate toward zero, bools read 1/0, strings parse
 * strictly (Python int(): surrounding ws, sign, digits with
 * single underscores between digits), null/containers fail. */
static int cub_py_int_node(const json_t *v, long *out) {
    if (!v) return 0;
    if (v->type == JSON_NUMBER) {
        *out = (long)v->num_val;
        return 1;
    }
    if (v->type == JSON_BOOL) {
        *out = v->bool_val ? 1 : 0;
        return 1;
    }
    if (v->type == JSON_STRING && v->str_val) {
        const char *s = v->str_val;
        while (*s == 32 || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
        int neg = 0;
        if (*s == '+' || *s == '-') { neg = (*s == '-'); s++; }
        if (!(*s >= '0' && *s <= '9')) return 0;
        long val = 0;
        int prev_us = 0;
        int any_digit = 0;
        for (; *s; s++) {
            if (*s >= '0' && *s <= '9') {
                any_digit = 1;
                prev_us = 0;
                if (val < 1000000000000000L) val = val * 10 + (*s - '0');
            } else if (*s == '_') {
                if (prev_us || !any_digit) return 0;
                prev_us = 1;
            } else break;
        }
        if (prev_us || !any_digit) return 0;
        while (*s == 32 || *s == 9 || *s == 10 || *s == 13 || *s == 11 || *s == 12) s++;
        if (*s != '\0') return 0;
        *out = neg ? -val : val;
        return 1;
    }
    return 0;
}

int cub_get_keep(const json_t *cfg) {
    const int default_keep = 2;   /* Python DEFAULT_KEEP */
    const json_t *keep = NULL;
    if (cfg && cfg->type == JSON_OBJECT) keep = json_obj_get(cfg, "keep");
    if (!keep) return default_keep;
    long v;
    if (!cub_py_int_node(keep, &v)) return default_keep;
    if (v < 1) v = 1;
    return (int)v;
}

/* PoP: _read_manifest @ agent/curator_backup.py:_read_manifest
 * Reads <snap_dir>/manifest.json as utf-8-sig (BOM stripped);
 * OSError/JSONDecodeError -> {}. Returns the parsed document
 * (any JSON type) or an empty object. Caller frees. */
json_t *cub_read_manifest_doc(const char *snap_dir) {
    char path[1024];
    if (!snap_dir || !snap_dir[0]) return json_object();
    if (snprintf(path, sizeof(path), "%s/manifest.json", snap_dir) >= (int)sizeof(path))
        return json_object();
    FILE *f = fopen(path, "rb");
    if (!f) return json_object();
    size_t cap = 4096, len = 0;
    char *data = malloc(cap);
    if (!data) { fclose(f); return json_object(); }
    size_t rd;
    while ((rd = fread(data + len, 1, cap - len - 1, f)) > 0) {
        len += rd;
        if (len + 1 >= cap) {
            cap *= 2;
            char *nd = realloc(data, cap);
            if (!nd) { free(data); fclose(f); return json_object(); }
            data = nd;
        }
    }
    fclose(f);
    data[len] = '\0';
    /* utf-8-sig: strip a leading BOM (EF BB BF). */
    const char *start = data;
    if (len >= 3 && (unsigned char)start[0] == 0xEF &&
        (unsigned char)start[1] == 0xBB && (unsigned char)start[2] == 0xBF)
        start += 3;
    char *err = NULL;
    json_t *doc = json_parse(start, &err);
    free(err);
    free(data);
    if (!doc) return json_object();
    return doc;
}

/* PoP: cub_utc_id @ agent/curator_backup.py:_utc_id */
char *cub_utc_id(const char *now_iso) {
    /* Python: (now.replace(microsecond=0)).isoformat()
     *   .removesuffix("+00:00").replace(":", "-") + "Z"
     * now_iso is an isoformat() string: drop any fractional part,
     * strip a trailing +00:00, dash every colon, append Z. */
    if (now_iso) {
        char *out = strdup(now_iso);
        if (!out) return NULL;
        char *dot = strchr(out, '.');
        if (dot) *dot = '\0';
        size_t len = strlen(out);
        if (len >= 6 && strcmp(out + len - 6, "+00:00") == 0) out[len - 6] = '\0';
        for (char *p = out; *p; p++)
            if (*p == ':') *p = '-';
        char *res = NULL;
        if (asprintf(&res, "%sZ", out) < 0) res = NULL;
        free(out);
        return res;
    }
    time_t t = time(NULL);
    struct tm g;
    gmtime_r(&t, &g);
    char *out = NULL;
    asprintf(&out, "%04d-%02d-%02dT%02d-%02d-%02dZ",
             g.tm_year + 1900, g.tm_mon + 1, g.tm_mday,
             g.tm_hour, g.tm_min, g.tm_sec);
    return out;
}

/* PoP: cub_load_config @ agent/curator_backup.py:_load_config */
char *cub_load_config(const char *config_path) {
    /* Python: config.yaml read. */
    if (!config_path) return strdup("{}");
    FILE *f = fopen(config_path, "r");
    if (!f) return strdup("{}");
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    size_t r = 0;
    if (buf) { r = fread(buf, 1, (size_t)n, f); buf[r] = '\0'; }
    fclose(f);
    if (!buf) return strdup("{}");
    return buf;
}

/* PoP: cub_is_enabled @ agent/curator_backup.py:is_enabled */
bool cub_is_enabled(const char *config_yaml) {
    /* Python: bool(_load_config().get("enabled", True)) where
     * _load_config is the curator.backup section dict; any
     * unreadable config behaves as {} (default ON). The port's
     * text seam now carries the section as JSON. */
    if (!config_yaml) return true;
    char *err = NULL;
    json_t *root = json_parse(config_yaml, &err);
    free(err);
    if (!root || root->type != JSON_OBJECT) {
        if (root) json_free(root);
        return true;
    }
    const json_t *v = json_obj_get(root, "enabled");
    bool r = true;
    if (v) {
        switch (v->type) {
        case JSON_BOOL: r = v->bool_val; break;
        case JSON_NUMBER: r = v->num_val != 0.0; break;
        case JSON_STRING: r = v->str_val && v->str_val[0] != '\0'; break;
        case JSON_NULL: r = false; break;
        case JSON_ARRAY: r = json_array_size(v) > 0; break;
        case JSON_OBJECT: r = json_object_size(v) > 0; break;
        default: r = true; break;
        }
    }
    json_free(root);
    return r;
}

/* PoP: cub_count_skill_files @ agent/curator_backup.py:_count_skill_files
 * Faithful rglob("SKILL.md") walk with is_excluded_skill_path
 * filtering: any full-path component in EXCLUDED_SKILL_DIRS
 * excludes; a support dir (references/templates/assets/scripts)
 * at idx>0 whose prefix dir contains a SKILL.md excludes.
 * Name match is ASCII case-insensitive (Windows ntpath fnmatch
 * semantics; POSIX Python would be case-sensitive). Symlinked
 * dirs are not followed (rglob default on this Python).
 * OSError on the base walk yields 0 like Python's guard. */
static const char *cub_excluded_dirs[] = {
    ".git", ".github", ".hub", ".archive", ".curator_backups", ".locks",
    ".hermes-dist", ".venv", "venv", "node_modules", "site-packages",
    "__pycache__", ".tox", ".nox", ".pytest_cache", ".mypy_cache", ".ruff_cache"
};

static int cub_ascii_ieq(const char *a, const char *b) {
    while (*a && *b) {
        char ca = *a, cb = *b;
        if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
        if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
        if (ca != cb) return 0;
        a++; b++;
    }
    return *a == '\0' && *b == '\0';
}

static int cub_is_excluded_skill_path(const char *path) {
    /* Split into components on '/' and backslash (92). */
    char buf[1024];
    snprintf(buf, sizeof(buf), "%s", path);
    for (char *p = buf; *p; p++)
        if (*p == 92) *p = '/';
    /* Collect component spans. */
    const char *parts[64];
    size_t part_off[64];
    int nparts = 0;
    char *save = NULL;
    /* strtok_r collapses separators; empty components (leading /)
     * still count as a PurePath root part in Python, which only
     * shifts idx values -- support check requires idx>0 anyway. */
    for (char *tok = strtok_r(buf, "/", &save); tok && nparts < 64;
         tok = strtok_r(NULL, "/", &save)) {
        parts[nparts] = tok;
        part_off[nparts] = (size_t)(tok - buf);
        nparts++;
    }
    for (int i = 0; i < nparts; i++) {
        for (size_t k = 0; k < sizeof(cub_excluded_dirs) / sizeof(cub_excluded_dirs[0]); k++)
            if (strcmp(parts[i], cub_excluded_dirs[k]) == 0) return 1;
    }
    static const char *support_dirs[] = {"references", "templates", "assets", "scripts"};
    for (int idx = 1; idx + 1 < nparts; idx++) {
        int is_sup = 0;
        for (size_t k = 0; k < 4; k++)
            if (strcmp(parts[idx], support_dirs[k]) == 0) is_sup = 1;
        if (!is_sup) continue;
        /* prefix = path up to the end of parts[idx-1]; check
         * <prefix>/SKILL.md exists. Rebuild from the original
         * string (drive-relative reconstruction mirrors
         * Path(*parts[:idx]) for our absolute fixture paths). */
        char prefix[1024];
        size_t plen = part_off[idx] + strlen(parts[idx - 1]);
        if (plen >= sizeof(prefix)) plen = sizeof(prefix) - 1;
        /* buf now has '/' separators and NULs between tokens;
         * reconstruct by joining tokens with '/'. */
        prefix[0] = '\0';
        for (int j = 0; j < idx; j++) {
            if (j > 0) strncat(prefix, "/", sizeof(prefix) - strlen(prefix) - 1);
            strncat(prefix, parts[j], sizeof(prefix) - strlen(prefix) - 1);
        }
        char probe[1200];
        snprintf(probe, sizeof(probe), "%s/SKILL.md", prefix);
        struct stat st;
        if (stat(probe, &st) == 0) return 1;
        (void)plen;
    }
    return 0;
}

static long cub_count_walk(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    long count = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0) continue;
        char *sub = NULL;
        if (asprintf(&sub, "%s/%s", dir, e->d_name) < 0) continue;
        if (hermes_dirent_is_dir(dir, e->d_name)) {
            count += cub_count_walk(sub);
        } else if (cub_ascii_ieq(e->d_name, "SKILL.md")) {
            if (!cub_is_excluded_skill_path(sub)) count++;
        }
        free(sub);
    }
    closedir(d);
    return count;
}

long cub_count_skill_files(const char *base) {
    if (!base || !*base) return 0;
    return cub_count_walk(base);
}

/* PoP: cub_write_manifest @ agent/curator_backup.py:_write_manifest */
int cub_write_manifest(const char *snap_dir, const char *manifest_json) {
    /* Python: manifest.json write. */
    if (!snap_dir || !manifest_json) return -1;
    char *path = NULL;
    asprintf(&path, "%s/manifest.json", snap_dir);
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); free(path); return -1; }
    fwrite(manifest_json, 1, strlen(manifest_json), w);
    fputc('\n', w);
    fclose(w);
    int rc = util_rename_replace(tmp, path);
    if (rc != 0) unlink(tmp);
    free(tmp);
    free(path);
    return rc == 0 ? 0 : -1;
}

/* PoP: cub_prune_old @ agent/curator_backup.py:_prune_old */
char *cub_prune_old(const char *backups_dir, long keep) {
    /* Python: delete regular snapshots beyond newest keep. */
    if (!backups_dir) return strdup("[]");
    DIR *d = opendir(backups_dir);
    if (!d) return strdup("[]");
    char **names = NULL;
    long count = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        {
            char **grown = realloc(names, (size_t)(count + 1) * sizeof(char *));
            /* cppcheck memleakOnRealloc: the old array was lost whenever the resize failed */
            if (!grown) break;
            names = grown;
        }
        names[count++] = strdup(e->d_name);
    }
    closedir(d);
    /* sort descending (newest first) */
    for (long i = 0; i < count; i++)
        for (long j = i + 1; j < count; j++)
            if (strcmp(names[j], names[i]) > 0) {
                char *t = names[i]; names[i] = names[j]; names[j] = t;
            }
    size_t cap = 256, len = 0;
    char *out = malloc(cap);
    if (!out) { for (long i = 0; i < count; i++) free(names[i]); free(names); return strdup("[]"); }
    strcpy(out, "[");
    bool first = true;
    for (long i = keep; i < count; i++) {
        char *path = NULL;
        asprintf(&path, "%s/%s", backups_dir, names[i]);
        /* skip partial snapshots (no manifest) */
        char *mf = NULL;
        asprintf(&mf, "%s/manifest.json", path);
        if (access(mf, F_OK) == 0) {
            char *cmd = NULL, *qpath = hcsstuck_shlex_quote(path);
            asprintf(&cmd, "rm -rf %s", qpath ? qpath : "");
            free(qpath);
            if (cmd) { system(cmd); free(cmd); }
            size_t need = len + strlen(names[i]) + 8;
            if (need > cap) {
                cap = need * 2;
                char *nb = realloc(out, cap);
                if (!nb) { free(mf); free(path); break; }
                out = nb;
            }
            if (!first) strcat(out, ",");
            strcat(out, "\"");
            strcat(out, names[i]);
            strcat(out, "\"");
            first = false;
            len = strlen(out);
        }
        free(mf);
        free(path);
    }
    strcat(out, "]");
    for (long i = 0; i < count; i++) free(names[i]);
    free(names);
    return out;
}

/* PoP: cub_read_manifest @ agent/curator_backup.py:_read_manifest */
char *cub_read_manifest(const char *snap_dir) {
    /* Python: manifest.json or {}. */
    if (!snap_dir) return strdup("{}");
    char *path = NULL;
    asprintf(&path, "%s/manifest.json", snap_dir);
    char *out = NULL;
    FILE *f = fopen(path, "r");
    if (f) {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (n > 0) {
            char *buf = malloc((size_t)n + 1);
            size_t r = 0;
            if (buf) { r = fread(buf, 1, (size_t)n, f); buf[r] = '\0'; out = buf; }
        }
        fclose(f);
    }
    free(path);
    return out ? out : strdup("{}");
}

/* PoP: cub_list_backups @ agent/curator_backup.py:list_backups */
char *cub_list_backups(void) {
    /* Python: restorable snapshots, newest first. */
    char *dir = cub_backups_dir();
    DIR *d = opendir(dir);
    if (!d) { free(dir); return strdup("[]"); }
    char **names = NULL;
    long count = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        {
            char **grown = realloc(names, (size_t)(count + 1) * sizeof(char *));
            /* cppcheck memleakOnRealloc: the old array was lost whenever the resize failed */
            if (!grown) break;
            names = grown;
        }
        names[count++] = strdup(e->d_name);
    }
    closedir(d);
    for (long i = 0; i < count; i++)
        for (long j = i + 1; j < count; j++)
            if (strcmp(names[j], names[i]) > 0) {
                char *t = names[i]; names[i] = names[j]; names[j] = t;
            }
    size_t cap = 1024, len = 0;
    char *out = malloc(cap);
    if (!out) { for (long i = 0; i < count; i++) free(names[i]); free(names); free(dir); return strdup("[]"); }
    strcpy(out, "[");
    bool first = true;
    for (long i = 0; i < count; i++) {
        char *snap = NULL;
        asprintf(&snap, "%s/%s", dir, names[i]);
        char *mf = cub_read_manifest(snap);
        if (strcmp(mf, "{}") != 0) {
            size_t need = len + strlen(names[i]) + strlen(mf) + 8;
            if (need > cap) {
                cap = need * 2;
                char *nb = realloc(out, cap);
                if (!nb) { free(mf); free(snap); break; }
                out = nb;
            }
            if (!first) strcat(out, ",");
            strcat(out, "{\"id\": \"");
            strcat(out, names[i]);
            strcat(out, "\", \"manifest\": ");
            strcat(out, mf);
            strcat(out, "}");
            first = false;
            len = strlen(out);
        }
        free(mf);
        free(snap);
    }
    strcat(out, "]");
    for (long i = 0; i < count; i++) free(names[i]);
    free(names);
    free(dir);
    return out;
}

/* PoP: cub_resolve_backup @ agent/curator_backup.py:_resolve_backup */
char *cub_resolve_backup(const char *backup_id) {
    /* Python: requested path or newest. */
    char *dir = cub_backups_dir();
    if (backup_id && *backup_id) {
        char *out = NULL;
        asprintf(&out, "%s/%s", dir, backup_id);
        free(dir);
        return out;
    }
    DIR *d = opendir(dir);
    if (!d) { free(dir); return NULL; }
    char best[512] = "";
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] == '.') continue;
        if (strcmp(e->d_name, best) > 0) snprintf(best, sizeof(best), "%s", e->d_name);
    }
    closedir(d);
    char *out = NULL;
    if (*best) asprintf(&out, "%s/%s", dir, best);
    free(dir);
    return out;
}

/* PoP: cub_restore_cron_skill_links @ agent/curator_backup.py:_restore_cron_skill_links */
int cub_restore_cron_skill_links(const char *snap_dir) {
    /* Python: reconcile backed-up cron skill links (no overwrite). */
    if (!snap_dir) return -1;
    char *src = NULL;
    asprintf(&src, "%s/cron-jobs.json", snap_dir);
    char *dst = cub_cron_jobs_file();
    if (access(src, F_OK) == 0 && access(dst, F_OK) != 0) {
        char *cmd = NULL, *qsrc = hcsstuck_shlex_quote(src), *qdst = hcsstuck_shlex_quote(dst);
        asprintf(&cmd, "cp %s %s", qsrc ? qsrc : "", qdst ? qdst : "");
        free(qsrc); free(qdst);
        if (cmd) { system(cmd); free(cmd); }
    }
    free(src);
    free(dst);
    return 0;
}

/* PoP: cub_rollback @ agent/curator_backup.py:rollback */
char *cub_rollback(const char *backup_id) {
    /* Python: restore skills from snapshot. */
    char *snap = cub_resolve_backup(backup_id);
    if (!snap) return strdup("{\"success\": false, \"error\": \"no backup\"}");
    char *skills = cub_skills_dir();
    char *cmd = NULL;
    /* three expansions of two paths; the quoted base stays valid when "/skills" is appended */
    {
        char *qsk = hcsstuck_shlex_quote(skills), *qsn = hcsstuck_shlex_quote(snap);
        asprintf(&cmd, "rm -rf %s && cp -a %s/skills %s 2>/dev/null",
                 qsk ? qsk : "", qsn ? qsn : "", qsk ? qsk : "");
        free(qsk); free(qsn);
    }
    int rc = system(cmd);
    free(cmd);
    cub_restore_cron_skill_links(snap);
    char *out = NULL;
    asprintf(&out, "{\"success\": %s, \"snapshot\": \"%s\"}", rc == 0 ? "true" : "false", snap);
    free(snap);
    free(skills);
    return out;
}

/* PoP: cub_format_size @ plugins/platforms/qqbot/chunked_upload.py:format_size */
char *cub_format_size(double n) {
    /* Python: human size. */
    char *out = NULL;
    if (n < 1024) asprintf(&out, "%.0f B", n);
    else if (n < 1024 * 1024) asprintf(&out, "%.1f KB", n / 1024);
    else if (n < 1024.0 * 1024 * 1024) asprintf(&out, "%.1f MB", n / (1024 * 1024));
    else asprintf(&out, "%.1f GB", n / (1024.0 * 1024 * 1024));
    return out;
}

/* PoP: cub_summarize_backups @ agent/curator_backup.py:summarize_backups */
char *cub_summarize_backups(void) {
    /* Python: human summary. */
    char *rows = cub_list_backups();
    if (!rows || strcmp(rows, "[]") == 0) {
        free(rows);
        return strdup("No curator snapshots yet.");
    }
    long count = 0;
    for (const char *p = rows; *p; p++) if (*p == '{') count++;
    char *out = NULL;
    asprintf(&out, "%ld curator snapshot(s) available.", count);
    free(rows);
    return out;
}

/*
 * Move staged entries back to their original paths.
 *
 * shutil.move moves *into* an existing destination directory rather than
 * replacing it, so a partially-completed extract leaves debris that would
 * bury the user's real skill one level deeper. Clear whatever the failed
 * extract created at each original path first, then move the staged copy
 * back.
 *
 * Returns a JSON array string of names that could not be restored, so the
 * caller can report an incomplete recovery instead of claiming success.
 */
typedef struct {
    char *orig;   /* original destination path */
    char *dest;   /* staged copy path */
} unstage_move_t;

/* PoP: cub_unstage @ agent/curator_backup.py:_unstage */
char *cub_unstage(unstage_move_t *moved, int n_moves) {
    char *failed_buf = strdup("");
    size_t failed_cap = 1;
    int failed_count = 0;

    for (int i = 0; i < n_moves; i++) {
        const char *orig = moved[i].orig;
        const char *dest = moved[i].dest;
        if (!orig || !dest) continue;

        struct stat st;
        bool orig_is_dir = (stat(orig, &st) == 0 && S_ISDIR(st.st_mode));
        bool orig_is_symlink = (lstat(orig, &st) == 0 && S_ISLNK(st.st_mode));

        /* Clear whatever the failed extract created at orig */
        if (orig_is_dir && !orig_is_symlink) {
            /* rmtree equivalent: use system rm -rf */
            char *cmd = NULL, *qorig = hcsstuck_shlex_quote(orig);
            asprintf(&cmd, "rm -rf %s", qorig ? qorig : "");
            free(qorig);
            if (cmd) { system(cmd); free(cmd); }
        } else if (orig_is_symlink || stat(orig, &st) == 0) {
            /* unlink equivalent */
            unlink(orig);
        }

        /* Move the staged copy back to orig */
        /* shutil.move(str(dest), str(orig)) */
        char *cmd = NULL, *qdest = hcsstuck_shlex_quote(dest), *qorig2 = hcsstuck_shlex_quote(orig);
        asprintf(&cmd, "mv %s %s", qdest ? qdest : "", qorig2 ? qorig2 : "");
        free(qdest); free(qorig2);
        if (cmd) {
            int rc = system(cmd);
            free(cmd);
            if (rc != 0) {
                /* Could not restore — record the name */
                const char *base = strrchr(orig, '/');
                const char *name = base ? base + 1 : orig;
                size_t name_len = strlen(name);
                size_t need = strlen(failed_buf) + name_len + 4; /* ,"" */
                if (need > failed_cap) {
                    size_t ncap = need * 2;
                    char *grown = realloc(failed_buf, ncap);
                    if (!grown) break;      /* cppcheck: the next strcat would deref NULL */
                    failed_buf = grown; failed_cap = ncap;
                }
                if (failed_count > 0) strcat(failed_buf, ",");
                strcat(failed_buf, "\"");
                strcat(failed_buf, name);
                strcat(failed_buf, "\"");
                failed_count++;
            }
        }
    }

    /* Wrap in JSON array */
    char *result = NULL;
    asprintf(&result, "[%s]", failed_buf ? failed_buf : "");
    free(failed_buf);
    return result;
}
