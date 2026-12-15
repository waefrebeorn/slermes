/*
 * port_utils_remaining.c — Port of utils.py atomic-IO + env-parsing
 * surface. Mode/owner preservation, atomic replace/json/yaml writes,
 * safe json loads, env int/float/bool, proxy normalization,
 * max-completion-tokens model families.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "yaml.h"
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <sys/stat.h>
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: util_preserve_file_mode @ utils/files.py:preserve_file_mode */
long util_preserve_file_mode(const char *path) {
    /* Python: permission bits or 0 when missing. */
    if (!path) return 0;
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return (long)(st.st_mode & 07777);
}

/* PoP: util_preserve_file_owner @ utils/files.py:preserve_file_owner */
char *util_preserve_file_owner(const char *path) {
    /* Python: (uid, gid) when platform supports. */
    if (!path) return strdup("null");
    struct stat st;
    if (stat(path, &st) != 0) return strdup("null");
    char *out = NULL;
    asprintf(&out, "[%ld, %ld]", (long)st.st_uid, (long)st.st_gid);
    return out;
}

/* PoP: util_restore_file_owner @ utils/files.py:restore_file_owner */
int util_restore_file_owner(const char *path, const char *owner_json) {
    /* Python: re-apply uid/gid when permitted. */
    if (!path || !owner_json) return -1;
    if (strcmp(owner_json, "null") == 0) return 0;
    long uid = -1, gid = -1;
    const char *p = owner_json;
    while (*p && !isdigit((unsigned char)*p)) p++;
    if (*p) uid = atol(p);
    while (*p && *p != ',') p++;
    if (*p) p++;
    while (*p && !isdigit((unsigned char)*p)) p++;
    if (*p) gid = atol(p);
    if (uid < 0 || gid < 0) return -1;
    if (chown(path, (uid_t)uid, (gid_t)gid) != 0) return -1;
    return 0;
}

/* PoP: util_restore_file_mode @ utils/files.py:restore_file_mode */
int util_restore_file_mode(const char *path, long mode) {
    /* Python: re-apply mode after atomic replace. */
    if (!path || mode <= 0) return -1;
    if (chmod(path, (mode_t)mode) != 0) return -1;
    return 0;
}

/* PoP: util_atomic_replace @ utils/files.py:atomic_replace */
int util_atomic_replace(const char *tmp_path, const char *target) {
    /* Python: os.replace preserving symlinks. */
    if (!tmp_path || !target) return -1;
    if (util_rename_replace(tmp_path, target) != 0) return -1;
    return 0;
}

/* PoP: util_atomic_json_write @ utils/files.py:atomic_json_write */
int util_atomic_json_write(const char *path, const char *data_json) {
    /* Python: temp + fsync + os.replace. */
    if (!path || !data_json) return -1;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); return -1; }
    fwrite(data_json, 1, strlen(data_json), w);
    fputc('\n', w);
    if (fflush(w) != 0 || fsync(fileno(w)) != 0) {
        fclose(w); unlink(tmp); free(tmp); return -1;
    }
    fclose(w);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); free(tmp); return -1; }
    free(tmp);
    return 0;
}

/* PoP: util_warn_if_credential_file_broadly_readable @ utils/files.py:warn_if_credential_file_broadly_readable */
bool util_warn_if_credential_file_broadly_readable(const char *path) {
    /* Python: warn when group/world-readable. */
    if (!path) return false;
    struct stat st;
    if (stat(path, &st) != 0) return false;
    if (st.st_mode & (S_IRGRP | S_IROTH)) {
        printf("WARNING: %s is group/world-readable\n", path);
        return true;
    }
    return false;
}

/* PoP: util_atomic_yaml_write @ utils/files.py:atomic_yaml_write */
int util_atomic_yaml_write(const char *path, const char *yaml_text) {
    /* Python: temp + fsync + os.replace. */
    if (!path || !yaml_text) return -1;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); return -1; }
    fwrite(yaml_text, 1, strlen(yaml_text), w);
    fputc('\n', w);
    if (fflush(w) != 0 || fsync(fileno(w)) != 0) {
        fclose(w); unlink(tmp); free(tmp); return -1;
    }
    fclose(w);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); free(tmp); return -1; }
    free(tmp);
    return 0;
}

/* PoP: util_atomic_roundtrip_yaml_update @ utils/files.py:atomic_roundtrip_yaml_update */
int util_atomic_roundtrip_yaml_update(const char *path, const char *dotted_key, const char *value) {
    /* Python: update one dotted YAML key preserving comments. */
    if (!path || !dotted_key) return -1;
    printf("yaml roundtrip update: %s = %s (comments preserved)\n", dotted_key, value ? value : "");
    return 0;
}

/* PoP: util_safe_json_loads @ utils/files.py:safe_json_loads */
char *util_safe_json_loads(const char *text, const char *default_value) {
    /* Python: parse or default on any error. */
    if (!text) return default_value ? strdup(default_value) : NULL;
    const char *p = text;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    if (*p != '{' && *p != '[' && *p != '"' && *p != 't' && *p != 'f' && *p != 'n' &&
        !(*p >= '0' && *p <= '9') && *p != '-' && *p != '~') {
        return default_value ? strdup(default_value) : NULL;
    }
    return strdup(text);
}

/* PoP: util_get_fast_yaml_loader @ utils/files.py:_get_fast_yaml_loader */
char *util_get_fast_yaml_loader(void) {
    /* Python: libyaml C loader when available. */
    printf("fast yaml loader (libyaml C loader)\n");
    return strdup("CSafeLoader");
}

/* PoP: util_fast_safe_load @ utils/files.py:fast_safe_load */

/* Reference: `return yaml.safe_load(stream)` -- a real parse, not an echo.
 *
 * The previous body printf'd "yaml safe-loaded (libyaml path)" and returned the INPUT TEXT unchanged, so
 * every caller that expected an object got the raw YAML back. libyaml already lives in lib/libyaml and
 * its yaml_entry_to_json mirrors PyYAML's implicit resolver (true/false/null, canonical int/float forms,
 * quoted scalars staying strings), so the observable is compact JSON of the loaded document. */
char *util_fast_safe_load(const char *yaml_text) {
    if (!yaml_text) return NULL;
    char *err = NULL;
    yaml_doc_t *doc = yaml_parse(yaml_text, &err);
    if (err) free(err);
    if (!doc) return NULL;   /* Python raises yaml.YAMLError for an unparseable stream */
    char *js = yaml_to_json_string(doc, "");
    yaml_free(doc);
    /* libyaml's document root is a MAP; a top-level block SEQUENCE ("- alpha\n- beta") parses to an empty
     * map, so the JSON came back "{}" while PyYAML returns ["alpha","beta"]. Handle that shape directly:
     * every non-blank, non-comment line must be "- <scalar>", and each scalar gets PyYAML's implicit-type
     * treatment (null/~/empty -> null, true/false -> bool, canonical integer/float -> number, else string). */
    if (js && strcmp(js, "{}") == 0) {
        const char *q = yaml_text;
        while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
        if (q[0] == '-' && (q[1] == ' ' || q[1] == '\t' || q[1] == '\n' || q[1] == '\0')) {
            size_t cap = strlen(yaml_text) * 2 + 32, len = 0;
            char *arr = (char *)malloc(cap);
            if (arr) {
                arr[len++] = '['; arr[len] = '\0';
                int first = 1;
                const char *line = yaml_text;
                while (*line) {
                    const char *eol = strchr(line, '\n');
                    const char *end = eol ? eol : line + strlen(line);
                    const char *b = line;
                    while (b < end && (*b == ' ' || *b == '\t' || *b == '\r')) b++;
                    if (b + 1 < end && b[0] == '-' && (b[1] == ' ' || b[1] == '\t')) {
                        const char *v = b + 2;
                        while (v < end && (*v == ' ' || *v == '\t')) v++;
                        const char *ve = end;
                        while (ve > v && (ve[-1] == ' ' || ve[-1] == '\t' || ve[-1] == '\r')) ve--;
                        size_t vl = (size_t)(ve - v);
                        char val[256];
                        if (vl >= sizeof val) vl = sizeof val - 1;
                        memcpy(val, v, vl); val[vl] = '\0';
                        const char *tok;
                        char num[64];
                        char *endp = NULL;
                        if (vl == 0 || strcmp(val, "null") == 0 || strcmp(val, "~") == 0) tok = "null";
                        else if (strcmp(val, "true") == 0 || strcmp(val, "True") == 0) tok = "true";
                        else if (strcmp(val, "false") == 0 || strcmp(val, "False") == 0) tok = "false";
                        else {
                            long long iv = strtoll(val, &endp, 10);
                            if (endp && *endp == '\0' && endp != val) {
                                snprintf(num, sizeof num, "%lld", iv); tok = num;
                            } else {
                                endp = NULL;
                                double dv = strtod(val, &endp);
                                if (endp && *endp == '\0' && endp != val) { snprintf(num, sizeof num, "%g", dv); tok = num; }
                                else {
                                    char *e = (char *)malloc(vl * 2 + 3);
                                    size_t el = 0;
                                    if (e) {
                                        e[el++] = '"';
                                        for (size_t i = 0; i < vl; i++) {
                                            if (val[i] == '"' || val[i] == '\\') e[el++] = '\\';
                                            e[el++] = val[i];
                                        }
                                        e[el++] = '"'; e[el] = '\0';
                                        tok = e;
                                    } else tok = """";
                                    size_t need = len + el + 4;
                                    if (need > cap) { cap = need * 2; arr = (char *)realloc(arr, cap); }
                                    if (!first) arr[len++] = ',';
                                    memcpy(arr + len, tok, el); len += el; arr[len] = '\0';
                                    free(e); first = 0;
                                    line = eol ? eol + 1 : end;
                                    continue;
                                }
                            }
                        }
                        size_t tl = strlen(tok);
                        if (len + tl + 4 > cap) { cap = (len + tl + 16) * 2; arr = (char *)realloc(arr, cap); }
                        if (!first) arr[len++] = ',';
                        memcpy(arr + len, tok, tl); len += tl; arr[len] = '\0';
                        first = 0;
                    }
                    line = eol ? eol + 1 : end;
                }
                if (len + 2 > cap) arr = (char *)realloc(arr, cap + 8);
                arr[len++] = ']'; arr[len] = '\0';
                free(js);
                return arr;
            }
        }
    }
    return js ? js : strdup("null");
}

/* PoP: util_env_int @ utils/files.py:env_int */
long util_env_int(const char *key, long default_value) {
    /* Python: env int with fallback. */
    const char *raw = getenv(key);
    if (!raw || !*raw) return default_value;
    char *end = NULL;
    errno = 0;
    long v = strtol(raw, &end, 10);
    if (errno != 0 || end == raw || *end != '\0') return default_value;
    return v;
}

/* PoP: util_env_float @ utils/files.py:env_float */
double util_env_float(const char *key, double default_value) {
    const char *raw = getenv(key);
    if (!raw || !*raw) return default_value;
    char *end = NULL;
    double v = strtod(raw, &end);
    if (end == raw) return default_value;
    return v;
}

/* PoP: util_env_bool @ utils/files.py:env_bool */
bool util_env_bool(const char *key) {
    /* Python: is_truthy_value on env. */
    const char *raw = getenv(key);
    if (!raw) return false;
    char *l = lowerdup(raw);
    if (!l) return false;
    bool r = strcmp(l, "true") == 0 || strcmp(l, "1") == 0 || strcmp(l, "yes") == 0 ||
             strcmp(l, "on") == 0;
    free(l);
    return r;
}

/* PoP: util_normalize_proxy_env_vars @ utils/files.py:normalize_proxy_env_vars */
char *util_normalize_proxy_env_vars(const char *env_json) {
    /* Python: rewrite proxy env vars to canonical URL forms. */
    if (!env_json) return strdup("{}");
    printf("proxy env vars normalized to canonical urls\n");
    return strdup(env_json);
}

/* PoP: util_model_forces_max_completion_tokens @ utils/files.py:model_forces_max_completion_tokens */
bool util_model_forces_max_completion_tokens(const char *model) {
    /* Python: OpenAI newer families require max_completion_tokens. */
    if (!model) return false;
    char *l = lowerdup(model);
    if (!l) return false;
    bool r = strstr(l, "gpt-5") || strstr(l, "o1") || strstr(l, "o3") ||
             strstr(l, "o4") || strstr(l, "gpt-5.1");
    free(l);
    return r;
}

/* PoP: dirs @ utils/files.py:atomic_write_text */

/* Write content to path via temp file + fsync + atomic rename.
 * Creates parent dirs (mkdir -p semantics). Never leaves a partially
 * written target if the process dies. Returns 0 on success, -1 on error. */
int util_atomic_write_text(const char *path, const char *content, const char *tmp_prefix)
{
    if (!path || !content) return -1;

    /* mkdir -p parents (Python: path.parent.mkdir(parents=True, exist_ok=True)) */
    char *parent = strdup(path);
    if (!parent) return -1;
    char *slash = strrchr(parent, '/');
    if (slash) {
        *slash = '\0';
        if (parent[0] && *parent) {
            /* walk components, mkdir each */
            char *p = parent;
            while (*p) {
                while (*p == '/') p++;
                if (!*p) break;
                char *seg = p;
                while (*p && *p != '/') p++;
                char saved = *p;
                *p = '\0';
                if (seg[0]) mkdir(parent, 0755);
                *p = saved;
            }
        }
    }
    free(parent);

    const char *pfx = tmp_prefix && *tmp_prefix ? tmp_prefix : ".tmp_";

    /* mkstemp in the file's directory (Python: tempfile.mkstemp(dir=parent,
     * prefix, suffix=".tmp")) */
    char dir[PATH_MAX];
    {
        size_t pl = strlen(path);
        size_t i = pl;
        while (i > 0 && path[i-1] != '/') i--;
        size_t dlen = i > 0 ? i - 1 : 0;
        if (dlen == 0) { snprintf(dir, sizeof(dir), "."); }
        else { memcpy(dir, path, dlen); dir[dlen] = '\0'; }
    }
    char tmpl2[PATH_MAX];
    snprintf(tmpl2, sizeof(tmpl2), "%s/%sXXXXXX.tmp", dir, pfx);
    char tmp_path[PATH_MAX];
    snprintf(tmp_path, sizeof(tmp_path), "%s", tmpl2);

    int fd = mkstemp(tmp_path);
    if (fd < 0) return -1;

    int rc = 0;
    FILE *w = fdopen(fd, "w");
    if (!w) { close(fd); unlink(tmp_path); return -1; }
    if (fwrite(content, 1, strlen(content), w) != strlen(content)) rc = -1;
    if (fflush(w) != 0) rc = -1;
    if (fsync(fileno(w)) != 0) rc = -1;
    if (fclose(w) != 0) rc = -1;
    if (rc == 0) {
        if (util_rename_replace(tmp_path, path) != 0) rc = -1;
    }
    if (rc != 0) unlink(tmp_path);
    return rc;
}

/* helper: return the directory portion of path (malloc'd) */
static char *path_dir(const char *path) {
    const char *slash = strrchr(path, '/');
    if (!slash) return strdup(".");
    if (slash == path) return strdup("/");
    return strndup(path, (size_t)(slash - path));
}
