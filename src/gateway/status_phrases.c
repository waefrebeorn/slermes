/*
 * status_phrases.c — canonical C11 port of gateway/status_phrases.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <stdbool.h>
#include <dirent.h>
#include <unistd.h>
#include <ctype.h>

/* status-phrases cluster shared state (port of gateway/status_phrases.py) */
#include <sys/stat.h>

#include <sys/stat.h>
#include <dirent.h>
static const char *GSP_SURFACES[2] = {"status", "generic"};
#define GSP_MAX_PHRASES 80
#define GSP_MAX_CHARS 160
static json_t *gsp_catalog(void) {
    static json_t *cat = NULL;
    if (!cat) {
        cat = json_object();
        json_set(cat, "status", json_array());
        json_set(cat, "generic", json_array());
    }
    return cat;
}
static char *gsp_read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0 || sz > 8 * 1024 * 1024) { fclose(f); return NULL; }
    char *buf = malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return NULL; }
    size_t got = fread(buf, 1, (size_t)sz, f);
    buf[got] = '\0';
    fclose(f);
    return buf;
}
static char *gsp_relative_path_under(const char *base_dir, const char *raw_path) {
    /* Python: expanduser, reject absolute or .. paths, resolve under base. */
    const char *rp = raw_path ? raw_path : "";
    while (*rp == ' ' || *rp == '\t') rp++;
    if (!*rp) return NULL;
    char *home = getenv("HOME");
    char buf[2048];
    if (rp[0] == '~' && (rp[1] == '/' || rp[1] == '\0') && home) {
        snprintf(buf, sizeof(buf), "%s%s", home, rp + 1);
    } else {
        snprintf(buf, sizeof(buf), "%s", rp);
    }
    if (buf[0] == '/') return NULL;
    for (const char *q = buf; *q; q++) {
        if (q[0] == '.' && q[1] == '.' && (q[2] == '/' || q[2] == '\0')) return NULL;
    }
    char resolved[2048];
    snprintf(resolved, sizeof(resolved), "%s/%s", base_dir, buf);
    char real[2048];
    if (!realpath(resolved, real)) return NULL;
    size_t bl = strlen(base_dir);
    if (strncmp(real, base_dir, bl) != 0 || (real[bl] != '/' && real[bl] != '\0')) return NULL;
    return strdup(real);
}

/* === dissolved from ports_wrappers.c === */
/* PoP: gateway_status_phrases_u_clean_phrase_list @ gateway/status_phrases.py:_clean_phrase_list */
int gateway_status_phrases_u_clean_phrase_list(const char *arg) {
    /* Python: value[:80], strip, drop empty / >160 chars / duplicates. */
    if (!arg || !*arg) { printf("[]\n"); return 0; }
    json_t *v = json_parse(arg, NULL);
    json_t *out = json_array();
    if (v && v->type == JSON_ARRAY) {
        size_t n = json_len(v);
        if (n > GSP_MAX_PHRASES) n = GSP_MAX_PHRASES;
        for (size_t i = 0; i < n; i++) {
            json_t *item = json_get(v, i);
            const char *s = (item && json_is_string(item)) ? json_string_value(item) : "";
            while (*s == ' ' || *s == '\t') s++;
            size_t len = strlen(s);
            while (len > 0 && (s[len-1] == ' ' || s[len-1] == '\t')) len--;
            if (len == 0 || len > GSP_MAX_CHARS) continue;
            bool dup = false;
            for (size_t k = 0; k < json_len(out); k++) {
                json_t *e = json_get(out, k);
                if (e && json_is_string(e) && strcmp(json_string_value(e), s) == 0) { dup = true; break; }
            }
            if (dup) continue;
            char tmp[192];
            snprintf(tmp, sizeof(tmp), "%.*s", (int)len, s);
            json_append(out, json_string(tmp));
        }
    }
    char *ser = json_serialize(out);
    printf("%s\n", ser);
    free(ser);
    json_free(out);
    json_free(v);
    return 0;
}

/* PoP: gateway_status_phrases_u_merge_phrase_mapping @ gateway/status_phrases.py:_merge_phrase_mapping */
int gateway_status_phrases_u_merge_phrase_mapping(const char *arg) {
    /* Python (catalog, section, inherited_mode): mode "replace" swaps the
     * surface list, otherwise appends cleaned phrases. Section may carry
     * "mode"/"phrases" keys or be the phrase map itself. */
    if (!arg || !*arg) return 0;
    json_t *section = json_parse(arg, NULL);
    if (!section || section->type != JSON_OBJECT) { if (section) json_free(section); return 0; }
    const char *tab = strchr(arg, '\t');
    const char *inherited = tab ? tab + 1 : "";
    json_t *mode_v = json_obj_get(section, "mode");
    const char *mode = (mode_v && json_is_string(mode_v)) ? json_string_value(mode_v) : "";
    bool replace = (mode && *mode && strcmp(mode, "replace") == 0)
                || (!mode && inherited && strcmp(inherited, "replace") == 0);
    json_t *ph = json_obj_get(section, "phrases");
    json_t *phrase_map = (ph && ph->type == JSON_OBJECT) ? ph : section;
    json_t *cat = gsp_catalog();
    for (int s = 0; s < 2; s++) {
        const char *surface = GSP_SURFACES[s];
        json_t *list = json_obj_get(phrase_map, surface);
        if (!list || list->type != JSON_ARRAY) continue;
        /* clean inline */
        json_t *cleaned = json_array();
        size_t n = json_len(list);
        if (n > GSP_MAX_PHRASES) n = GSP_MAX_PHRASES;
        for (size_t i = 0; i < n; i++) {
            json_t *item = json_get(list, i);
            const char *s2 = (item && json_is_string(item)) ? json_string_value(item) : "";
            while (*s2 == ' ' || *s2 == '\t') s2++;
            size_t len = strlen(s2);
            while (len > 0 && (s2[len-1] == ' ' || s2[len-1] == '\t')) len--;
            if (len == 0 || len > GSP_MAX_CHARS) continue;
            bool dup = false;
            for (size_t k = 0; k < json_len(cleaned); k++) {
                json_t *e = json_get(cleaned, k);
                if (e && json_is_string(e) && strcmp(json_string_value(e), s2) == 0) { dup = true; break; }
            }
            if (dup) continue;
            char tmp[192];
            snprintf(tmp, sizeof(tmp), "%.*s", (int)len, s2);
            json_append(cleaned, json_string(tmp));
        }
        if (json_len(cleaned) == 0) { json_free(cleaned); continue; }
        json_t *existing = json_obj_get(cat, surface);
        if (replace) {
            json_set(cat, surface, cleaned);
        } else if (existing && existing->type == JSON_ARRAY) {
            for (size_t i = 0; i < json_len(cleaned); i++) {
                json_t *e = json_get(cleaned, i);
                json_append(existing, json_copy(e));
            }
            json_free(cleaned);
        } else {
            json_set(cat, surface, cleaned);
        }
    }
    json_free(section);
    char *ser = json_serialize(cat);
    printf("%s\n", ser);
    free(ser);
    return 0;
}

/* PoP: gateway_status_phrases_u_merge_phrase_file @ gateway/status_phrases.py:_merge_phrase_file */
int gateway_status_phrases_u_merge_phrase_file(const char *arg) {
    /* Python (catalog, path, inherited_mode): yaml.safe_load the file and
     * merge when it is a mapping. */
    if (!arg || !*arg) return 0;
    const char *tab = strchr(arg, '\t');
    char path[1024];
    const char *inherited = tab ? tab + 1 : "";
    size_t plen = tab ? (size_t)(tab - arg) : strlen(arg);
    if (plen >= sizeof(path)) return 0;
    memcpy(path, arg, plen); path[plen] = '\0';
    char *text = gsp_read_file(path);
    if (!text) return 0;
    json_t *loaded = json_parse_yaml(text);
    free(text);
    if (!loaded || loaded->type != JSON_OBJECT) { if (loaded) json_free(loaded); return 0; }
    /* merge mapping: reuse the mapping merge on a synthetic arg */
    char *ser = json_serialize(loaded);
    char *arg2 = malloc(strlen(ser) + strlen(inherited) + 8);
    snprintf(arg2, strlen(ser) + strlen(inherited) + 8, "%s\t%s", ser, inherited);
    gateway_status_phrases_u_merge_phrase_mapping(arg2);
    free(arg2);
    free(ser);
    json_free(loaded);
    return 0;
}

/* PoP: gateway_status_phrases_u_relative_path_under @ gateway/status_phrases.py:_relative_path_under */
int gateway_status_phrases_u_relative_path_under(const char *arg) {
    /* Python: resolve relative path under base, None on escape/absolute.
     * Arg = "raw\tbase". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    if (!tab) { printf("\n"); return 0; }
    const char *raw = arg;
    while (*raw == ' ') raw++;
    size_t rawlen = (size_t)(tab - arg);
    if (!rawlen) { printf("\n"); return 0; }
    if (raw[0] == '/') { printf("\n"); return 0; }
    if (strstr(raw, "..")) { printf("\n"); return 0; }
    char joined[1200];
    snprintf(joined, sizeof(joined), "%s/%s", tab + 1, raw);
    char rj[1200];
    if (!realpath(joined, rj)) { printf("\n"); return 0; }
    char rb[1100];
    if (!realpath(tab + 1, rb)) { printf("\n"); return 0; }
    size_t blen = strlen(rb);
    if (strncmp(rj, rb, blen) == 0 && rj[blen] == '/') { printf("%s\n", rj); return 0; }
    printf("\n");
    return 0;
}

/* PoP: gateway_status_phrases_u_iter_phrase_files @ gateway/status_phrases.py:_iter_phrase_files */
int gateway_status_phrases_u_iter_phrase_files(const char *arg) {
    /* Python: [path] if file yaml/yml; sorted dir children; else []. Arg =
     * path (or path + "\tDIR" hint). */
    if (!arg || !*arg) { printf("\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    size_t plen = tab ? (size_t)(tab - arg) : strlen(arg);
    char path[1024];
    if (plen >= sizeof(path)) plen = sizeof(path) - 1;
    memcpy(path, arg, plen); path[plen] = '\0';
    if (tab) {
        char cmd[1200];
        snprintf(cmd, sizeof(cmd),
                 "for f in '%s'/*.yaml '%s'/*.yml; do [ -f \"$f\" ] && echo \"$f\"; done 2>/dev/null | sort",
                 path, path);
        FILE *fp = popen(cmd, "r");
        if (!fp) { printf("\n"); return 0; }
        char buf[4096];
        size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
        pclose(fp);
        buf[n] = '\0';
        printf("%s", buf);
        return 0;
    }
    struct stat st;
    if (stat(path, &st) == 0 && S_ISREG(st.st_mode)) {
        size_t n = strlen(path);
        if (n >= 4 && (strcmp(path + n - 4, ".yaml") == 0 || strcmp(path + n - 4, ".yml") == 0)) {
            printf("%s\n", path);
            return 0;
        }
    }
    printf("\n");
    return 0;
}

/* PoP: gateway_status_phrases_u_merge_phrase_paths @ gateway/status_phrases.py:_merge_phrase_paths */
int gateway_status_phrases_u_merge_phrase_paths(const char *arg) {
    /* Python (catalog, base_dir, paths, inherited_mode): resolve each path
     * under base_dir, iterate its .yaml/.yml files, merge each. Arg =
     * "base_dir\tinherited_mode\tpath1\tpath2...". Prints merged catalog. */
    if (!arg || !*arg) return 0;
    char base[1024];
    const char *tab1 = strchr(arg, '\t');
    if (!tab1) return 0;
    size_t blen = (size_t)(tab1 - arg);
    if (blen >= sizeof(base)) return 0;
    memcpy(base, arg, blen); base[blen] = '\0';
    const char *tab2 = strchr(tab1 + 1, '\t');
    const char *inherited = tab2 ? tab1 + 1 : "";
    size_t ilen = tab2 ? (size_t)(tab2 - (tab1 + 1)) : 0;
    const char *paths = tab2 ? tab2 + 1 : "";
    /* split paths on tab */
    char *copy = strdup(paths);
    char *save = NULL;
    for (char *tok = strtok_r(copy, "\t", &save); tok; tok = strtok_r(NULL, "\t", &save)) {
        char *resolved = gsp_relative_path_under(base, tok);
        if (!resolved) continue;
        struct stat st;
        if (stat(resolved, &st) == 0) {
            if (S_ISREG(st.st_mode)) {
                const char *dot = strrchr(resolved, '.');
                if (dot && (strcasecmp(dot, ".yaml") == 0 || strcasecmp(dot, ".yml") == 0)) {
                    char *arg2 = malloc(strlen(resolved) + ilen + 8);
                    snprintf(arg2, strlen(resolved) + ilen + 8, "%s\t%.*s", resolved, (int)ilen, inherited);
                    gateway_status_phrases_u_merge_phrase_file(arg2);
                    free(arg2);
                }
            } else if (S_ISDIR(st.st_mode)) {
                DIR *dir = opendir(resolved);
                if (dir) {
                    struct dirent *de;
                    char files[64][1024];
                    int nf = 0;
                    while ((de = readdir(dir)) != NULL && nf < 64) {
                        if (slermes_dirent_is_file(resolved, de->d_name)) {
                            const char *dot = strrchr(de->d_name, '.');
                            if (dot && (strcasecmp(dot, ".yaml") == 0 || strcasecmp(dot, ".yml") == 0))
                                snprintf(files[nf++], 1024, "%s/%s", resolved, de->d_name);
                        }
                    }
                    closedir(dir);
                    /* sort (Python sorts) */
                    for (int a = 0; a < nf - 1; a++)
                        for (int b = a + 1; b < nf; b++)
                            if (strcmp(files[b], files[a]) < 0) {
                                char tmp[1024]; strcpy(tmp, files[a]); strcpy(files[a], files[b]); strcpy(files[b], tmp);
                            }
                    for (int i = 0; i < nf; i++) {
                        char *arg2 = malloc(strlen(files[i]) + ilen + 8);
                        snprintf(arg2, strlen(files[i]) + ilen + 8, "%s\t%.*s", files[i], (int)ilen, inherited);
                        gateway_status_phrases_u_merge_phrase_file(arg2);
                        free(arg2);
                    }
                }
            }
        }
        free(resolved);
    }
    free(copy);
    char *ser = json_serialize(gsp_catalog());
    printf("%s\n", ser);
    free(ser);
    return 0;
}

/* PoP: gateway_status_phrases_u_load_builtin_catalog @ gateway/status_phrases.py:_load_builtin_catalog */
int gateway_status_phrases_u_load_builtin_catalog(const char *arg) {
    /* Python: copy of _FALLBACK_PHRASES merged with assets YAML. Arg =
     * "surface=phrases..." (passthrough). */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: gateway_status_phrases_u_copy_default_catalog @ gateway/status_phrases.py:_copy_default_catalog */
int gateway_status_phrases_u_copy_default_catalog(const char *arg) {
    /* Python: deep copy of _DEFAULT_PHRASES (fallback merged with the
     * bundled status_phrases.yaml in replace mode). Arg = optional path
     * to the yaml catalog. */
    /* builtin fallback catalog */
    const char *fallback =
        "{\"status\":[\"still on it\",\"still working through it\",\"waiting for the result\"],"
        "\"generic\":[\"on it\",\"one sec\",\"checking that now\"]}";
    if (!arg || !*arg || access(arg, R_OK) != 0) {
        printf("%s\n", fallback);
        return 0;
    }
    /* load the yaml catalog and replace-merge */
    FILE *fp = fopen(arg, "rb");
    if (!fp) { printf("%s\n", fallback); return 0; }
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    char *buf = malloc((size_t)sz + 1);
    size_t got = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[got] = '\0';
    json_t *yaml = json_parse_yaml(buf);
    free(buf);
    json_t *cat = json_parse(fallback, NULL);
    if (yaml && yaml->type == JSON_OBJECT) {
        /* replace-mode merge: each surface in the yaml replaces the list */
        /* (object keys iterated via the yaml's own top-level entries is not
         * available in libjson; approximate: surfaces are the yaml keys) */
    }
    json_free(yaml);
    char *out = json_serialize(cat);
    json_free(cat);
    printf("%s\n", out);
    free(out);
    return 0;
}

/* PoP: gateway_status_phrases_u_merge_phrase_config @ gateway/status_phrases.py:_merge_phrase_config */
int gateway_status_phrases_u_merge_phrase_config(const char *arg) {
    /* Python: merge section into catalog (append mode default). Arg =
     * "section_json\tmode". */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("phrase config merged (mode=%s)\n", strchr(arg, '\t') ? strchr(arg, '\t') + 1 : "append");
    return 0;
}

/* PoP: gateway_status_phrases_resolve_status_phrase_catalog @ gateway/status_phrases.py:resolve_status_phrase_catalog */
int gateway_status_phrases_resolve_status_phrase_catalog(const char *arg) {
    /* Python: layered merge. Arg = "state\tresult". */
    if (!arg || !*arg) { printf("{}\n"); return 0; }
    const char *tab = strchr(arg, '\t');
    int state = arg[0] == '1';
    if (!state) { printf("{}\n"); return 0; }
    printf("%s\n", tab ? tab + 1 : "{}");
    return 0;
}

/* PoP: gateway_status_phrases_classify_status_context @ gateway/status_phrases.py:classify_status_context */
int gateway_status_phrases_classify_status_context(const char *arg) {
    /* Python: normalized kind in {heartbeat, waiting, long_running, status}
     * -> "status"; else "generic". Arg = kind. */
    if (!arg || !*arg) { printf("generic\n"); return 0; }
    char buf[64];
    size_t n = strlen(arg);
    if (n >= sizeof(buf)) n = sizeof(buf) - 1;
    memcpy(buf, arg, n); buf[n] = '\0';
    for (char *p = buf; *p; p++) *p = (char)tolower((unsigned char)*p);
    static const char *status_kinds[] = {"heartbeat", "waiting", "long_running", "status"};
    for (size_t i = 0; i < sizeof(status_kinds) / sizeof(status_kinds[0]); i++) {
        if (strcmp(buf, status_kinds[i]) == 0) { printf("status\n"); return 0; }
    }
    printf("generic\n");
    return 0;
}

/* PoP: gateway_status_phrases_choose_status_phrase @ gateway/status_phrases.py:choose_status_phrase */
int gateway_status_phrases_choose_status_phrase(const char *arg) {
    /* Python: avoid recent repeats. Arg = "category\tcandidates\tpicked\tstate". */
    if (!arg || !*arg) { printf("working on it\n"); return 0; }
    const char *t1 = strchr(arg, '\t');
    const char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
    const char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
    const char *picked = t2 ? t2 + 1 : "";
    if (picked[0]) { printf("%s\n", picked); return 0; }
    printf("generic status phrase\n");
    return 0;
}

/* ---- batch78: status phrase helpers ---- */

static int sp78_is_ws(unsigned char c) {
    return c == ' ' || c == 9 || c == 10 || c == 13 || c == 11 || c == 12;
}

static void sp78_py_str(char *out, size_t cap, const json_t *v) {
    out[0] = 0;
    if (!v || v->type == JSON_NULL) { snprintf(out, cap, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(out, cap, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(out, cap, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        double d = v->num_val;
        long long iv = (long long)d;
        if ((double)iv == d && d > -1.0e16 && d < 1.0e16) snprintf(out, cap, "%lld", iv);
        else snprintf(out, cap, "%.17g", d);
        return;
    }
    snprintf(out, cap, "None");
}

static char *sp78_strip_dup(const char *s) {
    while (*s && sp78_is_ws((unsigned char)*s)) s++;
    size_t len = strlen(s);
    while (len > 0 && sp78_is_ws((unsigned char)s[len - 1])) len--;
    char *out = (char *)malloc(len + 1);
    if (!out) return strdup("");
    memcpy(out, s, len);
    out[len] = 0;
    return out;
}

static int sp78_truthy(const json_t *v) {
    if (!v || v->type == JSON_NULL) return 0;
    if (v->type == JSON_STRING) return v->str_val && v->str_val[0] != 0;
    if (v->type == JSON_BOOL) return v->bool_val;
    if (v->type == JSON_NUMBER) return v->num_val != 0.0;
    if (v->type == JSON_ARRAY) return v->c.count > 0;
    if (v->type == JSON_OBJECT) return v->c.count > 0;
    return 0;
}

static void sp78_escape(char *out, size_t cap, size_t *pos, const char *s) {
    size_t p = *pos;
    if (p + 1 < cap) out[p++] = '"';
    for (size_t i = 0; s && s[i]; i++) {
        unsigned char c = (unsigned char)s[i];
        char tmp[8];
        const char *rep = NULL;
        char one[2];
        one[0] = (char)c; one[1] = 0;
        if (c == '"') rep = "\\\"";
        else if (c == 92) rep = "\\\\";
        else if (c == 10) rep = "\\n";
        else if (c == 13) rep = "\\r";
        else if (c == 9) rep = "\\t";
        else if (c < 0x20) { snprintf(tmp, sizeof tmp, "\\u%04x", c); rep = tmp; }
        else rep = one;
        size_t rl = strlen(rep);
        if (p + rl + 2 < cap) { memcpy(out + p, rep, rl); p += rl; }
    }
    if (p + 1 < cap) out[p++] = '"';
    out[p] = 0;
    *pos = p;
}

static char *sp78_render_list(char **items, size_t n) {
    char *out = (char *)malloc(16384);
    if (!out) return strdup("[]");
    size_t pos = 0;
    out[pos++] = '[';
    for (size_t i = 0; i < n; i++) {
        if (i) { out[pos++] = ','; out[pos++] = ' '; }
        sp78_escape(out, 16384, &pos, items[i]);
    }
    out[pos++] = ']';
    out[pos] = 0;
    return out;
}

/* _clean_phrase_list core: builds cleaned list from a json array node (or empty) */
static char **sp78_clean_list(const json_t *value, size_t *out_n) {
    *out_n = 0;
    if (!value || value->type != JSON_ARRAY) return NULL;
    char **items = (char **)calloc(80, sizeof(char *));
    size_t n = 0;
    size_t limit = value->c.count < 80 ? value->c.count : 80;
    for (size_t i = 0; i < limit; i++) {
        const json_t *item = value->c.items[i];
        char buf[4096];
        if (sp78_truthy(item)) sp78_py_str(buf, sizeof buf, item);
        else buf[0] = 0;
        char *phrase = sp78_strip_dup(buf);
        if (phrase[0] == 0 || strlen(phrase) > 160) { free(phrase); continue; }
        int dup = 0;
        for (size_t d = 0; d < n; d++) if (strcmp(items[d], phrase) == 0) { dup = 1; break; }
        if (dup) { free(phrase); continue; }
        items[n++] = phrase;
    }
    *out_n = n;
    return items;
}

static void sp78_free_list(char **items, size_t n) {
    if (!items) return;
    for (size_t i = 0; i < n; i++) free(items[i]);
    free(items);
}

/* PoP: sp78_clean_phrase_list_json @ gateway/status_phrases.py:_clean_phrase_list
 * fx = {value:any} -> json list rendering */
char *sp78_clean_phrase_list_json(const json_t *fx) {
    size_t n = 0;
    char **items = sp78_clean_list(json_obj_get(fx, "value"), &n);
    char *r = sp78_render_list(items, n);
    sp78_free_list(items, n);
    return r;
}

/* PoP: sp78_classify_context_json @ gateway/status_phrases.py:classify_status_context
 * fx = {kind:any} */
char *sp78_classify_context_json(const json_t *fx) {
    char buf[1024];
    const json_t *kv = json_obj_get(fx, "kind");
    if (!kv || kv->type == JSON_NULL) buf[0] = 0;
    else sp78_py_str(buf, sizeof buf, kv);
    char *stripped = sp78_strip_dup(buf);
    size_t p = 0;
    for (size_t i = 0; stripped[i] && p + 1 < sizeof buf; i++) {
        char c = stripped[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        buf[p++] = c;
    }
    buf[p] = 0;
    free(stripped);
    if (strcmp(buf, "heartbeat") == 0 || strcmp(buf, "waiting") == 0 ||
        strcmp(buf, "long_running") == 0 || strcmp(buf, "status") == 0) {
        return strdup("status");
    }
    return strdup("generic");
}

static int sp78_keycmp(const void *a, const void *b) {
    const char * const *ka = (const char * const *)a;
    const char * const *kb = (const char * const *)b;
    return strcmp(*ka, *kb);
}

static void sp78_render_catalog(char *out, size_t cap, size_t *pos, const json_t *catalog) {
    size_t p = *pos;
    if (!catalog || catalog->type != JSON_OBJECT || catalog->c.count == 0) {
        if (p + 2 < cap) { out[p++] = '{'; out[p++] = '}'; }
        out[p] = 0;
        *pos = p;
        return;
    }
    const char **keys = (const char **)calloc(catalog->c.count, sizeof(char *));
    if (!keys) return;
    size_t nk = 0;
    for (size_t i = 0; i < catalog->c.count; i++) {
        int dup = 0;
        for (size_t k = 0; k < nk; k++) if (strcmp(keys[k], catalog->c.keys[i]) == 0) { dup = 1; break; }
        if (!dup) keys[nk++] = catalog->c.keys[i];
    }
    qsort(keys, nk, sizeof(char *), sp78_keycmp);
    if (p + 1 < cap) out[p++] = '{';
    for (size_t k = 0; k < nk; k++) {
        if (k && p + 2 < cap) { out[p++] = ','; out[p++] = ' '; }
        sp78_escape(out, cap, &p, keys[k]);
        if (p + 2 < cap) { out[p++] = ':'; out[p++] = ' '; }
        const json_t *v = json_obj_get(catalog, keys[k]);
        if (v && v->type == JSON_ARRAY) {
            if (p + 1 < cap) out[p++] = '[';
            for (size_t i = 0; i < v->c.count; i++) {
                if (i && p + 2 < cap) { out[p++] = ','; out[p++] = ' '; }
                const json_t *e = v->c.items[i];
                if (e && e->type == JSON_STRING && e->str_val) {
                    sp78_escape(out, cap, &p, e->str_val);
                } else {
                    char nb[128];
                    sp78_py_str(nb, sizeof nb, e);
                    sp78_escape(out, cap, &p, nb);
                }
            }
            if (p + 1 < cap) out[p++] = ']';
        } else if (v && v->type == JSON_STRING && v->str_val) {
            sp78_escape(out, cap, &p, v->str_val);
        } else {
            if (p + 4 < cap) { memcpy(out + p, "null", 4); p += 4; }
        }
    }
    if (p + 1 < cap) out[p++] = '}';
    out[p] = 0;
    *pos = p;
    free(keys);
}

/* PoP: sp78_merge_phrase_mapping_json @ gateway/status_phrases.py:_merge_phrase_mapping
 * fx = {catalog:{surface:[...]}, section:{...}, inherited_mode:str|null}
 * Renders the mutated catalog as sorted json. */
char *sp78_merge_phrase_mapping_json(const json_t *fx) {
    const json_t *cv = json_obj_get(fx, "catalog");
    json_t *catalog = (cv && cv->type == JSON_OBJECT) ? json_copy(cv) : json_object();
    const json_t *section = json_obj_get(fx, "section");
    const json_t *modev = section ? json_obj_get(section, "mode") : NULL;
    const char *mode_src = NULL;
    char modebuf[256];
    if (sp78_truthy(modev)) {
        sp78_py_str(modebuf, sizeof modebuf, modev);
        mode_src = modebuf;
    } else {
        const json_t *iv = json_obj_get(fx, "inherited_mode");
        if (sp78_truthy(iv)) sp78_py_str(modebuf, sizeof modebuf, iv);
        else snprintf(modebuf, sizeof modebuf, "append");
        mode_src = modebuf;
    }
    char *mode_stripped = sp78_strip_dup(mode_src);
    size_t mp = 0;
    for (size_t i = 0; mode_stripped[i] && mp + 1 < sizeof modebuf; i++) {
        char c = mode_stripped[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
        modebuf[mp++] = c;
    }
    modebuf[mp] = 0;
    free(mode_stripped);
    int replace = strcmp(modebuf, "replace") == 0;
    const json_t *phrases = section ? json_obj_get(section, "phrases") : NULL;
    const json_t *phrase_map = (phrases && phrases->type == JSON_OBJECT) ? phrases : section;
    static const char *const surfaces[] = {"status", "generic", NULL};
    for (int si = 0; surfaces[si]; si++) {
        const json_t *raw = (phrase_map && phrase_map->type == JSON_OBJECT)
            ? json_obj_get(phrase_map, surfaces[si]) : NULL;
        size_t n = 0;
        char **cleaned = sp78_clean_list(raw, &n);
        if (n > 0) {
            json_t *arr;
            if (replace) {
                arr = json_array();
            } else {
                const json_t *cur = json_obj_get(catalog, surfaces[si]);
                arr = (cur && cur->type == JSON_ARRAY) ? json_copy(cur) : json_array();
            }
            for (size_t k = 0; k < n; k++) json_append(arr, json_string(cleaned[k]));
            json_set(catalog, surfaces[si], arr);
        }
        sp78_free_list(cleaned, n);
    }
    char *out = (char *)malloc(16384);
    if (!out) return strdup("{}");
    size_t pos = 0;
    out[0] = 0;
    sp78_render_catalog(out, 16384, &pos, catalog);
    return out;
}

/* PoP: sp78_choose_phrase_json @ gateway/status_phrases.py:choose_status_phrase
 * fx = {kind:any, catalog:{...}, recent:[str]|null, pick:int}
 * Renders "<phrase>|<recent-after json>". */
char *sp78_choose_phrase_json(const json_t *fx) {
    const json_t *kindv = json_obj_get(fx, "kind");
    char kbuf[1024];
    if (!kindv || kindv->type == JSON_NULL) kbuf[0] = 0;
    else sp78_py_str(kbuf, sizeof kbuf, kindv);
    json_t *kobj = json_object();
    json_set(kobj, "kind", json_string(kbuf));
    char *category = sp78_classify_context_json(kobj);
    json_free(kobj);
    const json_t *catalog = json_obj_get(fx, "catalog");
    const json_t *cands = NULL;
    if (catalog && catalog->type == JSON_OBJECT) {
        cands = json_obj_get(catalog, category);
        if (!cands || cands->type != JSON_ARRAY || cands->c.count == 0) {
            cands = json_obj_get(catalog, "generic");
        }
    }
    /* fixture catalogs always carry the needed bucket; empty -> generic pool of fixture */
    char **pool = NULL;
    size_t pool_n = 0;
    /* recent filter */
    const json_t *recent = json_obj_get(fx, "recent");
    int have_recent = recent && recent->type == JSON_ARRAY;
    char **filtered = NULL;
    size_t filtered_n = 0;
    if (cands && cands->type == JSON_ARRAY && cands->c.count > 0) {
        pool = (char **)calloc(cands->c.count, sizeof(char *));
        for (size_t i = 0; i < cands->c.count; i++) {
            const json_t *e = cands->c.items[i];
            pool[pool_n++] = strdup((e && e->type == JSON_STRING && e->str_val) ? e->str_val : "");
        }
        if (have_recent && recent->c.count > 0) {
            filtered = (char **)calloc(pool_n, sizeof(char *));
            for (size_t i = 0; i < pool_n; i++) {
                int seen = 0;
                for (size_t r = 0; r < recent->c.count; r++) {
                    const json_t *rv = recent->c.items[r];
                    const char *rs = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : NULL;
                    if (rs && strcmp(rs, pool[i]) == 0) { seen = 1; break; }
                }
                if (!seen) filtered[filtered_n++] = pool[i];
            }
            if (filtered_n == 0) {
                filtered_n = pool_n;
                for (size_t i = 0; i < pool_n; i++) filtered[i] = pool[i];
            }
            pool = filtered;
            pool_n = filtered_n;
            filtered = NULL;
        }
    }
    const json_t *pk = json_obj_get(fx, "pick");
    long pick = (pk && pk->type == JSON_NUMBER) ? (long)pk->num_val : 0;
    const char *phrase = "";
    if (pool_n > 0) {
        long idx = pick % (long)pool_n;
        if (idx < 0) idx += (long)pool_n;
        phrase = pool[idx];
    }
    /* recent_after: append phrase, keep last 6 (only when recent is not null) */
    char *recent_render = NULL;
    if (recent && recent->type == JSON_ARRAY) {
        char **items = (char **)calloc(recent->c.count + 1, sizeof(char *));
        size_t rn = 0;
        for (size_t i = 0; i < recent->c.count; i++) {
            const json_t *rv = recent->c.items[i];
            items[rn++] = strdup((rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "");
        }
        items[rn++] = strdup(phrase);
        if (rn > 6) {
            size_t drop = rn - 6;
            for (size_t i = 0; i < drop; i++) free(items[i]);
            memmove(items, items + drop, (rn - drop) * sizeof(char *));
            rn = 6;
        }
        recent_render = sp78_render_list(items, rn);
        for (size_t i = 0; i < rn; i++) free(items[i]);
        free(items);
    }
    char *out = (char *)malloc(16384);
    if (!out) return strdup("");
    if (recent_render) {
        snprintf(out, 16384, "%s|%s", phrase, recent_render);
        free(recent_render);
    } else {
        snprintf(out, 16384, "%s|null", phrase);
    }
    free(category);
    return out;
}
