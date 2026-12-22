/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include <windows.h>
#include "watercup.h"
#include "slermes_json.h"


#include "hermes_retry_utils.h"
extern bool is_zai_coding_overload_error(const char *base_url, const char *model, const retry_utils_err_t *err);
static void part_str(char *dst, size_t dstsz, const json_t *v) {
    if (!v || v->type == JSON_NULL) { dst[0] = '\0'; return; }
    if (v->type == JSON_STRING) { snprintf(dst, dstsz, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_BOOL) { snprintf(dst, dstsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val) snprintf(dst, dstsz, "%lld", (long long)v->num_val);
        else snprintf(dst, dstsz, "%.15g", v->num_val);
        return;
    }
    if (v->type == JSON_OBJECT) {
        size_t pos = 0;
        dst[pos++] = '{';
        for (size_t i = 0; i < v->c.count; i++) {
            const char *k = v->c.keys ? v->c.keys[i] : "";
            char kv[256], vv[256];
            part_str(kv, sizeof(kv), json_string(k));
            /* key rendered quoted below manually */
            (void)kv;
            json_t *vvv = v->c.items[i];
            part_str(vv, sizeof(vv), vvv);
            if (pos + 2 < dstsz) { if (i) { dst[pos++] = ','; dst[pos++] = ' '; } }
            int w = snprintf(dst + pos, dstsz - pos, "'%s': %s", k, vv);
            if (w > 0) pos += (size_t)w < dstsz - pos ? (size_t)w : dstsz - pos - 1;
        }
        if (pos + 1 < dstsz) dst[pos++] = '}';
        dst[pos] = '\0';
        return;
    }
    dst[0] = '\0';
}
static void run_one(const char *arg) {
    WCUP_BEGIN("is_zai_coding_overload_error");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    retry_utils_err_t e;
    memset(&e, 0, sizeof(e));
    const json_t *sc = fx ? json_obj_get(fx, "status_code") : NULL;
    e.status_code = (sc && sc->type == JSON_NUMBER) ? (int)sc->num_val : 0;
    /* _error_text: str(error), message, body, response joined, non-None */
    const char *keys[4] = {"err_text", "message", "body", "response"};
    size_t n = 0;
    e.text[0] = '\0';
    for (int k = 0; k < 4; k++) {
        const json_t *v = fx ? json_obj_get(fx, keys[k]) : NULL;
        if (!v || v->type == JSON_NULL) continue;
        char part[2048];
        part_str(part, sizeof(part), v);
        if (n) { if (n + 1 < sizeof(e.text)) e.text[n++] = ' '; }
        for (const char *q = part; *q && n + 1 < sizeof(e.text); q++) e.text[n++] = *q;
    }
    e.text[n] = '\0';
    const json_t *bv = fx ? json_obj_get(fx, "base_url") : NULL;
    const json_t *mv = fx ? json_obj_get(fx, "model") : NULL;
    const char *base = (bv && bv->type == JSON_STRING) ? bv->str_val : NULL;
    const char *model = (mv && mv->type == JSON_STRING) ? mv->str_val : NULL;
    bool r = is_zai_coding_overload_error(base, model, &e);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("is_zai_coding_overload_error");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
