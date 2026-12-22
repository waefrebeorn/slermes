/* gate: _assistant_copy_text
 * Wired harness: calls cli_assistant_copy_text
 * (hermes_cli/cli.c) with the fixture content node
 * (content_hex decoded to a string node for byte-exact
 * fixtures; absent -> NULL, Python None). The previous
 * harness echoed the fixture expected field.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern char *cli_assistant_copy_text(const json_t *content);

static int ct_hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static int ct_has_key(const json_t *fx, const char *key) {
    if (!fx || fx->type != JSON_OBJECT) return 0;
    for (size_t k = 0; k < fx->c.count; k++)
        if (strcmp(fx->c.keys[k], key) == 0) return 1;
    return 0;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_assistant_copy_text");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        json_t *owned = NULL;
        const json_t *content = fx ? json_obj_get(fx, "content") : NULL;
        if (ct_has_key(fx, "content_hex")) {
            const json_t *hv = json_obj_get(fx, "content_hex");
            if (hv && hv->type == JSON_STRING && hv->str_val) {
                char buf[8192];
                size_t o = 0;
                for (const char *h = hv->str_val; h[0] && h[1] && o < sizeof(buf) - 1; h += 2)
                    buf[o++] = (char)(ct_hexval(h[0]) * 16 + ct_hexval(h[1]));
                buf[o] = '\0';
                owned = json_string(buf);
                content = owned;
            }
        }
        char *res = cli_assistant_copy_text(content);
        WCUP_VALSTR(res ? res : "");
        free(res);
        if (owned) json_free(owned);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_assistant_copy_text");
    }
    return 0;
}
