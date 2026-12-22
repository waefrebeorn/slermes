/*
 * file_sync.c — canonical C11 port of tools/environments/file_sync.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: tools_environments_file_sync_u_resolve_host_path @ tools/environments/file_sync.py:_resolve_host_path */
int tools_environments_file_sync_u_resolve_host_path(const char *arg) {
    /* Python: first host whose remote == remote_path, else None. Arg =
     * "remote_path\thost=remote\thost=remote..." */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("\n"); return 0; }
    size_t rlen = (size_t)(tab - arg);
    const char *p = tab + 1;
    while (*p) {
        const char *eq = strchr(p, '=');
        const char *t2 = strchr(p, '\t');
        if (eq && (!t2 || eq < t2)) {
            size_t remote_len = (t2 ? (size_t)(t2 - eq - 1) : strlen(eq + 1));
            if (remote_len == rlen && strncmp(eq + 1, arg, rlen) == 0) {
                printf("%.*s\n", (int)(eq - p), p);
                return 0;
            }
        }
        p = t2 ? t2 + 1 : p + strlen(p);
    }
    printf("\n");
    return 0;
}

/* ── Fixture-shaped file-sync ports (batch 42) ─────────────────────── */

/* PoP: fs42_credential_host_paths_json @ tools/environments/file_sync.py:_credential_host_paths */
/* fx = {"mounts": [any], "resolved": {host_path: resolved}} → sorted csv */
char *fs42_credential_host_paths_json(const json_t *fx) {
    const json_t *mounts = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "mounts") : NULL;
    const json_t *resolved = fx ? json_obj_get(fx, "resolved") : NULL;
    const char *items[256];
    char storage[256][1024];
    size_t n = 0;
    if (mounts && mounts->type == JSON_ARRAY) {
        for (size_t i = 0; i < mounts->c.count && n < 256; i++) {
            const json_t *e = mounts->c.items[i];
            if (!e || e->type != JSON_OBJECT) continue;
            const json_t *hv = json_obj_get(e, "host_path");
            if (!hv || hv->type != JSON_STRING || !hv->str_val || !hv->str_val[0]) continue;
            const char *orig = hv->str_val;
            const char *res = orig;
            if (resolved && resolved->type == JSON_OBJECT) {
                const json_t *rv = json_obj_get(resolved, orig);
                if (rv && rv->type == JSON_STRING && rv->str_val) res = rv->str_val;
            }
            snprintf(storage[n], sizeof(storage[0]), "%s", res);
            items[n] = storage[n];
            n++;
        }
    }
    /* set semantics: dedupe preserving first occurrence order is NOT python set order;
     * twin renders sorted(set) for determinism of the comparison value */
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++)
            if (strcmp(items[j], items[i]) < 0) {
                const char *tmp = items[i]; items[i] = items[j]; items[j] = tmp;
            }
    size_t cap = 16384, len = 0;
    char *out = malloc(cap);
    out[0] = '\0';
    const char *prev = NULL;
    for (size_t i = 0; i < n; i++) {
        if (prev && strcmp(prev, items[i]) == 0) continue;
        prev = items[i];
        size_t l = strlen(items[i]);
        if (len + l + 2 > cap) { cap = (len + l + 2) * 2 + 64; out = (char *)realloc(out, cap); }
        if (len) out[len++] = ',';
        memcpy(out + len, items[i], l);
        len += l;
        out[len] = '\0';
    }
    return out;
}

static bool fs42_in_resolved_set(const json_t *fx, const char *key, const char *val) {
    const json_t *arr = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, key) : NULL;
    if (!arr || arr->type != JSON_ARRAY) return false;
    for (size_t i = 0; i < arr->c.count; i++) {
        const json_t *t = arr->c.items[i];
        if (t && t->type == JSON_STRING && t->str_val &&
            strcmp(t->str_val, val) == 0) return true;
    }
    return false;
}
static const char *fs42_resolve_str(const json_t *fx, const char *p, char *buf, size_t bufsz) {
    const json_t *map = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "resolved") : NULL;
    if (map && map->type == JSON_OBJECT) {
        const json_t *v = json_obj_get(map, p);
        if (v && v->type == JSON_STRING && v->str_val) {
            snprintf(buf, bufsz, "%s", v->str_val);
            return buf;
        }
    }
    snprintf(buf, bufsz, "%s", p);
    return buf;
}

/* PoP: fs42_is_upload_only_host_path_json @ tools/environments/file_sync.py:_is_upload_only_host_path */
/* fx = {"host_path": str, "set": [str], "resolved": {p: resolved}} */
bool fs42_is_upload_only_host_path_json(const json_t *fx) {
    const json_t *hv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "host_path") : NULL;
    const char *host_path = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
    char resolved_buf[1600];
    const char *resolved = fs42_resolve_str(fx, host_path, resolved_buf, sizeof(resolved_buf));
    return fs42_in_resolved_set(fx, "set", resolved);
}

/* PoP: fs42_infer_host_path_json @ tools/environments/file_sync.py:_infer_host_path */
/* fx = {"remote_path": str, "mapping": [[host, remote]], "upload_only": [str], "resolved": {}} */
char *fs42_infer_host_path_json(const json_t *fx) {
    const json_t *rv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "remote_path") : NULL;
    const char *remote_path = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
    const json_t *mapping = fx ? json_obj_get(fx, "mapping") : NULL;
    if (mapping && mapping->type == JSON_ARRAY) {
        for (size_t i = 0; i < mapping->c.count; i++) {
            const json_t *pair = mapping->c.items[i];
            if (!pair || pair->type != JSON_ARRAY || pair->c.count < 2) continue;
            const json_t *hv = pair->c.items[0];
            const json_t *rev = pair->c.items[1];
            const char *host = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
            const char *remote = (rev && rev->type == JSON_STRING && rev->str_val) ? rev->str_val : "";
            /* _is_upload_only_host_path(host, upload_only) */
            char resolved_buf[1600];
            const char *resolved_host = fs42_resolve_str(fx, host, resolved_buf, sizeof(resolved_buf));
            if (fs42_in_resolved_set(fx, "upload_only", resolved_host)) continue;
            /* posixpath.dirname(remote) */
            char remote_dir[1600];
            {
                /* posixpath.dirname: strip trailing slashes (keep root), cut at last '/' */
                snprintf(remote_dir, sizeof(remote_dir), "%s", remote);
                size_t rl2 = strlen(remote_dir);
                while (rl2 > 1 && remote_dir[rl2-1] == '/') remote_dir[--rl2] = '\0';
                char *slash = strrchr(remote_dir, '/');
                if (slash) {
                    if (slash == remote_dir) { slash[1] = '\0'; }
                    else *slash = '\0';
                } else {
                    snprintf(remote_dir, sizeof(remote_dir), ".");
                }
            }
            size_t dl = strlen(remote_dir);
            if (strncmp(remote_path, remote_dir, dl) == 0 && remote_path[dl] == '/') {
                /* str(Path(host).parent / remote_path[len(remote_dir)+1:]) — ntpath parent */
                char host_parent[1600];
                snprintf(host_parent, sizeof(host_parent), "%s", host);
                for (size_t k = 0; host_parent[k]; k++)
                    if (host_parent[k] == '/') host_parent[k] = '\\';
                {
                    char *bslash = strrchr(host_parent, '\\');
                    if (bslash) *bslash = '\0';
                }
                const char *rest = remote_path + dl + 1;
                /* Path join renders rest with host separator: convert / in rest to \ */
                char rest_n[1600];
                snprintf(rest_n, sizeof(rest_n), "%s", rest);
                for (size_t k = 0; rest_n[k]; k++)
                    if (rest_n[k] == '/') rest_n[k] = '\\';
                char *out = NULL;
                asprintf(&out, "%s\\%s", host_parent, rest_n);
                return out;
            }
        }
    }
    return strdup("null");
}
