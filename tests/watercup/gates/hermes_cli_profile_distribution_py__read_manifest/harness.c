/* gate: hermes_cli_profile_distribution_py__read_manifest
 *
 * _load_skin_from_yaml takes a PATH, so the fixture is the file CONTENT (base64: argv mangles bytes)
 * and both sides write it to a temp file first. Cup: canonical JSON, or "null" -- which is what the
 * reference answers for a missing file, bad YAML, a non-mapping, or a mapping without "name".
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *hermes_cli_profile_distribution_read_manifest_json(const char *path);

static void b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int val = 0, bits = 0;
    size_t o = 0;
    for (const char *p = in; *p && *p != '='; p++) {
        const char *q = strchr(T, *p);
        if (!q) continue;
        val = (val << 6) | (int)(q - T);
        bits += 6;
        if (bits >= 8) { bits -= 8; if (o + 1 < cap) out[o++] = (char)((val >> bits) & 0xFF); }
    }
    out[o] = '\0';
}

static void emit(json_t *v, char *out, size_t cap, size_t *o) {
    char tmp[64];
    if (!v) return;
    switch (v->type) {
    case JSON_NULL: snprintf(tmp, sizeof tmp, "null"); break;
    case JSON_BOOL: snprintf(tmp, sizeof tmp, "%s", v->bool_val ? "true" : "false"); break;
    case JSON_NUMBER: {
        double d = v->num_val;
        if (d == (double)(long long)d) snprintf(tmp, sizeof tmp, "%lld", (long long)d);
        else { char fb[40]; json_float_repr(d, fb, sizeof fb); snprintf(tmp, sizeof tmp, "%s", fb); }
        break;
    }
    case JSON_STRING: {
        size_t L = strlen(v->str_val);
        if (*o + 2 < cap) out[(*o)++] = '"';
        for (size_t i = 0; i < L; i++) {
            unsigned char ch = (unsigned char)v->str_val[i];
            if (ch == '"' || ch == '\\') { if (*o + 2 < cap) out[(*o)++] = '\\'; if (*o + 1 < cap) out[(*o)++] = (char)ch; }
            else if (ch < 0x20) { char e[8]; snprintf(e, sizeof e, "\\u%04x", ch); for (char *q = e; *q && *o + 1 < cap; q++) out[(*o)++] = *q; }
            else if (*o + 1 < cap) out[(*o)++] = (char)ch;
        }
        if (*o + 1 < cap) out[(*o)++] = '"';
        break;
    }
    case JSON_ARRAY:
        if (*o + 1 < cap) out[(*o)++] = '[';
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) { if (*o + 1 < cap) out[(*o)++] = ','; }
            emit(v->c.items[i], out, cap, o);
        }
        if (*o + 1 < cap) out[(*o)++] = ']';
        break;
    case JSON_OBJECT: {
        /* sort keys: the cup must not depend on document order */
        size_t n = v->c.count;
        const char **keys = (const char **)malloc(sizeof(char *) * (n ? n : 1));
        if (!keys) break;
        for (size_t i = 0; i < n; i++) keys[i] = v->c.keys[i];
        for (size_t a = 1; a < n; a++) {
            const char *k = keys[a];
            size_t b = a;
            while (b > 0 && strcmp(keys[b - 1], k) > 0) { keys[b] = keys[b - 1]; b--; }
            keys[b] = k;
        }
        if (*o + 1 < cap) out[(*o)++] = '{';
        for (size_t i = 0; i < n; i++) {
            if (i) { if (*o + 1 < cap) out[(*o)++] = ','; }
            json_t *ks = json_string(keys[i]);
            emit(ks, out, cap, o);
            json_free(ks);
            if (*o + 1 < cap) out[(*o)++] = ':';
            emit(json_obj_get(v, keys[i]), out, cap, o);
        }
        if (*o + 1 < cap) out[(*o)++] = '}';
        free(keys);
        break;
    }
    }
    if (v->type == JSON_NULL || v->type == JSON_BOOL || v->type == JSON_NUMBER) {
        size_t L = strlen(tmp);
        for (size_t i = 0; i < L && *o + 1 < cap; i++) out[(*o)++] = tmp[i];
    }
    out[*o < cap ? *o : cap - 1] = '\0';
}

static void trace_one(const char *b64) {
    static char content[65536];
    static char cupbuf[131072];
    b64d(b64, content, sizeof content);
    /* RELATIVE to the cwd: this box exports TEMP as the POSIX path /tmp, which a native Windows exe
     * cannot open -- fopen failed, yaml_parse_file saw no file, and every fixture answered "null"
     * (the gate read that as PORT BLIND). */
    char path[1024];
    static unsigned long seq = 0;
    char dir[1024];
    /* ONE sequence number per input. Incrementing twice left the dead path counter and the
     * directory counter out of step, which is invisible until a stale directory survives a
     * crashed run and the next input inherits it. */
    snprintf(dir, sizeof dir, "watercup_pdm_dir_%lu", ++seq);
    int mkdir_rc = mkdir(dir, 0777);
    if (mkdir_rc != 0) {
        /* A silent mkdir failure is how "the fixture was written" and "the port saw nothing" were
         * true at the same time. Remove any stale directory and retry once, then give up loudly. */
        remove(path); rmdir(dir);
        mkdir_rc = mkdir(dir, 0777);
        if (mkdir_rc != 0) { fprintf(stderr, "HARNESS DEFECT: cannot create %s\n", dir); exit(3); }
    }
    snprintf(path, sizeof path, "%s/distribution.yaml", dir);
    FILE *f = fopen(path, "wb");
    if (getenv("PDM_DBG")) fprintf(stderr, "DBG dir=[%s] path=[%s] mkdir=%d f=%s\n", dir, path, mkdir_rc, f ? "ok" : "NULL");
    if (f) { fwrite(content, 1, strlen(content), f); fclose(f); }

    WCUP_BEGIN("hermes_cli_profile_distribution_read_manifest_json");
    /* The cup machinery may chdir between the write and the call, which makes a RELATIVE fixture
     * path invisible to the port even though the harness just wrote it (measured: "null" for every
     * input while the same directory answers "error" from a shell). Resolve to an absolute path
     * before the call -- same rule as the temp-path lesson. */
    char absdir[2048];
    if (!_fullpath(absdir, dir, sizeof absdir)) snprintf(absdir, sizeof absdir, "%s", dir);
    char *js = hermes_cli_profile_distribution_read_manifest_json(absdir);
    size_t o = 0;
    if (!js) { snprintf(cupbuf, sizeof cupbuf, "null"); }
    else {
        char cupbuf_src[256]; snprintf(cupbuf_src, sizeof cupbuf_src, "%s", js);
        json_t *j = json_parse(js, NULL);
        free(js);
        /* "error" is NOT JSON. Parsing it failed, and reporting "null" for it made a faithful port
         * look like a stub: four fixtures whose reference answer was "error" were all scored as
         * null for a whole cycle. Any non-JSON sentinel is emitted as a quoted string. */
        if (!j) snprintf(cupbuf, sizeof cupbuf, "%s", cupbuf_src);   /* bare sentinel: the twin answers the token, not a quoted string */
        else { emit(j, cupbuf, sizeof cupbuf, &o); json_free(j); }
    }
    if (getenv("SKIN_DBG")) fprintf(stderr, "TXT[%s]\n", cupbuf);
    if (getenv("PDM_DBG")) fprintf(stderr, "TXT[%s]\n", cupbuf);
    WCUP_VALSTR(cupbuf);
    char cup[64];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("hermes_cli_profile_distribution_read_manifest_json");
    remove(path); rmdir(dir);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <b64-content>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) trace_one(argv[i]);
    return 0;
}
