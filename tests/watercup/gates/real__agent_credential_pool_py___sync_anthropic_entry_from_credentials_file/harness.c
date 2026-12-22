/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern char *cc1117_CredentialPool_sync_anthropic_entry_from_credentials_file_json(const json_t *fx);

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
    WCUP_BEGIN("cc1117_CredentialPool_sync_anthropic_entry_from_credentials_file_json");
    char *err = NULL;
    json_t *rawfx = json_parse(arg, &err);
    const json_t *hxv = rawfx ? json_obj_get(rawfx, "fx_hex") : NULL;
    char *decoded = (hxv && hxv->type == JSON_STRING && hxv->str_val) ? hex_decode(hxv->str_val) : NULL;
    json_t *fx = decoded ? json_parse(decoded, &err) : rawfx;
    free(decoded);
    if (fx != rawfx && rawfx) json_free(rawfx);
    free(err);
    char *r = cc1117_CredentialPool_sync_anthropic_entry_from_credentials_file_json(fx);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    free(r);
    if (fx && fx != rawfx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
