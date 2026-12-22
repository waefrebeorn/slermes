
/* Water-cup harness: _client_declares(client_obj, flag).
 * Fixture is {"declared":[flags...], "flag":"NAME"}. The C port answers from a declaration registry,
 * so the harness registers exactly the flags the fixture declares -- the same attribute set the twin
 * puts on its stub object -- then asks both sides the same question.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int client_declares(const char *client_obj, const char *flag);
extern int client_declare(const char *client_obj, const char *flag);
extern void client_declare_reset(void);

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
    for (int a = 2; a < argc; a++) {
        WCUP_BEGIN("client_declares");
        b64d(argv[a], text, sizeof text);
        json_t *spec = json_parse(text, NULL);
        if (!spec) { fprintf(stderr, "HARNESS DEFECT: fixture is not JSON\n"); exit(3); }
        client_declare_reset();
        json_t *decl = json_obj_get(spec, "declared");
        if (decl && decl->type == JSON_ARRAY)
            for (size_t i = 0; i < decl->c.count; i++) {
                json_t *it = decl->c.items[i];
                const char *f = (it && it->type == JSON_STRING) ? it->str_val : NULL;
                if (f) client_declare("widget", f);
            }
        const char *flag = json_get_str(spec, "flag", NULL);
        int got = client_declares("widget", flag ? flag : "");
        char cupbuf[16];
        snprintf(cupbuf, sizeof cupbuf, "%s", got ? "true" : "false");
        if (getenv("CD_DBG")) fprintf(stderr, "TXT[%s] flag=[%s]\n", cupbuf, flag ? flag : "");
        WCUP_VALSTR(cupbuf);
        char cup[64];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("client_declares");
        json_free(spec);
    }
    return 0;
}
