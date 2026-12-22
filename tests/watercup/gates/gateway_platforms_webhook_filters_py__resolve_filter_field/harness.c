/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


static void wf_ctx(const json_t *fx, const char **event_type, json_t **headers_out) {
    const json_t *ev = fx ? json_obj_get(fx, "event_type") : NULL;
    *event_type = (ev && ev->type == JSON_STRING) ? ev->str_val : "";
    const json_t *hv = fx ? json_obj_get(fx, "headers") : NULL;
    *headers_out = (hv && hv->type == JSON_OBJECT) ? (json_t *)hv : NULL;
}
static void wf_render(char *dst, size_t dstsz, const json_t *v) {
    if (!v) { snprintf(dst, dstsz, "<MISSING>"); return; }
    if (v->type == JSON_STRING) { snprintf(dst, dstsz, "%s", v->str_val ? v->str_val : ""); return; }
    if (v->type == JSON_NULL) { snprintf(dst, dstsz, "None"); return; }
    if (v->type == JSON_BOOL) { snprintf(dst, dstsz, "%s", v->bool_val ? "True" : "False"); return; }
    if (v->type == JSON_NUMBER) {
        if (v->num_val == (double)(long long)v->num_val) snprintf(dst, dstsz, "%lld", (long long)v->num_val);
        else snprintf(dst, dstsz, "%.15g", v->num_val);
        return;
    }
    {
        char *d = json_dumps_default((json_t *)v);
        snprintf(dst, dstsz, "%s", d ? d : "");
        free(d);
    }
}

extern json_t *wf_resolve_field(const json_t *field_v, const json_t *payload, const char *event_type, const json_t *headers);
static void run_one(const char *arg) {
    WCUP_BEGIN("wf_resolve_field");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *event_type = NULL;
    json_t *headers = NULL;
    wf_ctx(fx, &event_type, &headers);
    json_t *r = wf_resolve_field(json_obj_get(fx, "field"),
                                 json_obj_get(fx, "payload"), event_type, headers);
    char buf[2048];
    wf_render(buf, sizeof(buf), r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("wf_resolve_field");
    json_free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
