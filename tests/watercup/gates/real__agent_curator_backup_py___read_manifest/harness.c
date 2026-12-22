/* gate: _read_manifest
 * Wired harness: materializes a temp snapshot dir per fixture
 * (manifest_text verbatim, else manifest serialized as JSON,
 * else no file) and calls cub_read_manifest
 * (curator_backup_ports.c). The previous harness echoed the
 * fixture expected field. Renders id/reason/keys for objects,
 * type:<python-type> otherwise, like the strengthened twin.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern json_t *cub_read_manifest_doc(const char *snap_dir);

static void render_scalar(char *buf, size_t bufsz, const json_t *v) {
    if (!v || v->type == JSON_NULL) { snprintf(buf, bufsz, "None"); return; }
    if (v->type == JSON_STRING) { snprintf(buf, bufsz, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(buf, bufsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val)
            snprintf(buf, bufsz, "%lld", (long long)v->num_val);
        else
            snprintf(buf, bufsz, "%.17g", v->num_val);
        return;
    }
    snprintf(buf, bufsz, "?");
}

static int cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

static bool fx_has_key(const json_t *fx, const char *key) {
    if (!fx || fx->type != JSON_OBJECT) return false;
    for (size_t k = 0; k < fx->c.count; k++)
        if (strcmp(fx->c.keys[k], key) == 0) return true;
    return false;
}

static void py_str_scalar(char *buf, size_t bufsz, const json_t *v) {
    /* Python str() of a JSON scalar (twin manifest_text arm). */
    render_scalar(buf, bufsz, v);
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_read_manifest");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *tmp = getenv("TMP");
        if (!tmp || !*tmp) tmp = getenv("TEMP");
        if (!tmp || !*tmp) tmp = ".";
        char dir[512];
        snprintf(dir, sizeof(dir), "%s/wcmanifest_gate_%d", tmp, i);
        remove(dir);
        mkdir(dir, 0777);
        char mpath[640];
        snprintf(mpath, sizeof(mpath), "%s/manifest.json", dir);
        remove(mpath);
        if (fx_has_key(fx, "manifest_text_hex")) {
            const json_t *hv = json_obj_get(fx, "manifest_text_hex");
            if (hv && hv->type == JSON_STRING && hv->str_val) {
                FILE *f = fopen(mpath, "wb");
                if (f) {
                    const char *h = hv->str_val;
                    while (h[0] && h[1]) {
                        int hi = (h[0] >= '0' && h[0] <= '9') ? h[0] - '0'
                                 : (h[0] >= 'a' && h[0] <= 'f') ? h[0] - 'a' + 10
                                 : (h[0] >= 'A' && h[0] <= 'F') ? h[0] - 'A' + 10 : 0;
                        int lo = (h[1] >= '0' && h[1] <= '9') ? h[1] - '0'
                                 : (h[1] >= 'a' && h[1] <= 'f') ? h[1] - 'a' + 10
                                 : (h[1] >= 'A' && h[1] <= 'F') ? h[1] - 'A' + 10 : 0;
                        fputc(hi * 16 + lo, f);
                        h += 2;
                    }
                    fclose(f);
                }
            }
        } else if (fx_has_key(fx, "manifest_text")) {
            char txt[2048];
            py_str_scalar(txt, sizeof(txt), json_obj_get(fx, "manifest_text"));
            FILE *f = fopen(mpath, "wb");
            if (f) { fwrite(txt, 1, strlen(txt), f); fclose(f); }
        } else if (fx_has_key(fx, "manifest")) {
            char *js = json_dumps(json_obj_get(fx, "manifest"), 0);
            FILE *f = fopen(mpath, "wb");
            if (f && js) { fwrite(js, 1, strlen(js), f); fclose(f); }
            free(js);
        }
        json_t *r = cub_read_manifest_doc(dir);
        char buf[2048];
        if (r && r->type == JSON_OBJECT) {
            char idb[256], rsb[256];
            render_scalar(idb, sizeof(idb), json_obj_get(r, "id"));
            render_scalar(rsb, sizeof(rsb), json_obj_get(r, "reason"));
            char keys_s[1024];
            keys_s[0] = 0;
            if (r->c.count > 0) {
                char **keys = malloc(r->c.count * sizeof(char *));
                if (keys) {
                    for (size_t k = 0; k < r->c.count; k++) keys[k] = r->c.keys[k];
                    qsort(keys, r->c.count, sizeof(char *), cmp_str);
                    size_t off = 0;
                    for (size_t k = 0; k < r->c.count && off < sizeof(keys_s) - 1; k++) {
                        int w = snprintf(keys_s + off, sizeof(keys_s) - off, "%s%s", k ? "," : "", keys[k]);
                        if (w > 0) off += (size_t)w;
                    }
                    free(keys);
                }
            }
            snprintf(buf, sizeof(buf), "id=%s|reason=%s|keys=%s", idb, rsb, keys_s);
        } else if (r) {
            const char *tn = "NoneType";
            if (r->type == JSON_ARRAY) tn = "list";
            else if (r->type == JSON_STRING) tn = "str";
            else if (r->type == JSON_BOOL) tn = "bool";
            else if (r->type == JSON_NUMBER)
                tn = (r->num_val == (double)(long long)r->num_val) ? "int" : "float";
            snprintf(buf, sizeof(buf), "type:%s", tn);
        } else {
            snprintf(buf, sizeof(buf), "type:NoneType");
        }
        WCUP_VALSTR(buf);
        if (r) json_free(r);
        remove(mpath);
        rmdir(dir);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_read_manifest");
    }
    return 0;
}
