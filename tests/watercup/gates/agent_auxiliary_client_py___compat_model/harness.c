
/* Water-cup harness: _compat_model(client, model, cached_default).
 * Fixture is {"urls":[base_url|null,...],"model":str|null,"cached":str|null}. urls are the three objects
 * the reference inspects (client, client._client, client.client); null means that wrapper is absent.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *aux__compat_model_resolved(const char *const base_urls[], const char *model,
                                        const char *cached_default);

static int b64d(const char *in, char *out, size_t cap) {
    static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    size_t o = 0; int v = 0, bits = 0;
    for (const char *p = in; *p && o + 1 < cap; p++) {
        const char *q = strchr(T, *p); if (!q) break;
        v = (v << 6) | (int)(q - T); bits += 6;
        if (bits >= 8) { bits -= 8; out[o++] = (char)((v >> bits) & 0xFF); }
    }
    out[o] = '\0'; return (int)o;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <raw> <b64>\n", argv[0]); return 2; }
    static char text[65536];
    static char urlbuf[4][1024];
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("aux__compat_model_resolved");
        b64d(argv[a], text, sizeof text);
        json_t *spec = json_parse(text, NULL);
        if (!spec) { fprintf(stderr, "HARNESS DEFECT: fixture is not JSON\n"); exit(3); }
        const char *urls[4] = { NULL, NULL, NULL, NULL };
        json_t *arr = json_obj_get(spec, "urls");
        if (arr && arr->type == JSON_ARRAY) {
            /* A null entry means "that wrapper object does not exist" -- the reference skips it
             * (obj and ...). The C API takes a NULL-TERMINATED list, so absent wrappers must be
             * COMPACTED out, not left as holes: a hole would terminate the scan early and a wrapper
             * that does exist would never be inspected (fixture [2] caught exactly that). */
            size_t n = arr->c.count < 3 ? arr->c.count : 3;
            size_t k = 0;
            for (size_t i = 0; i < n; i++) {
                json_t *it = arr->c.items[i];
                if (it && it->type == JSON_STRING && it->str_val && *it->str_val) {
                    snprintf(urlbuf[k], sizeof urlbuf[k], "%s", it->str_val);
                    urls[k] = urlbuf[k];   /* NOT urls[k++] = urlbuf[k-1]: both read k, which is unspecified order (UB) and silently mis-pointed the array */
                    k++;
                }
            }
        }
        const char *model = json_get_str(spec, "model", NULL);
        const char *cached = json_get_str(spec, "cached", NULL);
        char *got = aux__compat_model_resolved(urls, model, cached);
        char cupbuf[2048];
        if (!got) snprintf(cupbuf, sizeof cupbuf, "null");
        else snprintf(cupbuf, sizeof cupbuf, "%s", got);
        if (getenv("CM_DBG")) fprintf(stderr, "TXT[%s] model=[%s] cached=[%s]\n", cupbuf,
                                      model ? model : "", cached ? cached : "");
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("aux__compat_model_resolved");
        free(got);
        json_free(spec);
    }
    return 0;
}
