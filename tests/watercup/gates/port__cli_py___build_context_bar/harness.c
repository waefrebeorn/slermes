/* gate: build_context_bar — real C port cc1419_build_context_bar_json */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "slermes_http.h"
#include "watercup.h"
#include "slermes_json.h"

extern char *cc1419_build_context_bar_json(const json_t *fx);

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static char *hex_decode(const char *hex) {
    size_t n = strlen(hex);
    char *out = malloc(n / 2 + 1);
    size_t pos = 0;
    for (size_t i = 0; i + 1 < n; i += 2) {
        int a = hexval(hex[i]), b = hexval(hex[i + 1]);
        if (a < 0 || b < 0) break;
        out[pos++] = (char)((a << 4) | b);
    }
    out[pos] = '\0';
    return out;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cc1419_build_context_bar_json");
    char *err = NULL;
    char *cpy = strdup(arg);
    json_t *rawfx = json_parse(cpy, &err);
    const json_t *hxv = rawfx ? json_obj_get(rawfx, "fx_hex") : NULL;
    char *decoded = (hxv && hxv->type == JSON_STRING && hxv->str_val) ? hex_decode(hxv->str_val) : NULL;
    json_t *fx = decoded ? json_parse(decoded, &err) : rawfx;
    free(decoded);
    char *r = cc1419_build_context_bar_json(fx);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    free(r);
    if (fx && fx != rawfx) json_free(fx);
    if (rawfx && fx != rawfx) json_free(rawfx);
    free(err); free(cpy);
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
