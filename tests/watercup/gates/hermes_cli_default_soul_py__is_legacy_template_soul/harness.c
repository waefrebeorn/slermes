/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


extern bool hermes_cli_default_soul_is_legacy(const char *text);
static void run_one(const char *arg) {
    WCUP_BEGIN("hermes_cli_default_soul_is_legacy");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const json_t *tv = fx ? json_obj_get(fx, "text_hex") : NULL;
    const char *hex = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
    static char textbuf[8192];
    size_t tpos = 0;
    for (size_t i = 0; hex[i] && hex[i+1] && tpos + 1 < sizeof(textbuf); i += 2) {
        int hi = (hex[i]>='0'&&hex[i]<='9') ? hex[i]-'0' : (hex[i]>='a'?hex[i]-'a'+10:hex[i]-'A'+10);
        int lo = (hex[i+1]>='0'&&hex[i+1]<='9') ? hex[i+1]-'0' : (hex[i+1]>='a'?hex[i+1]-'a'+10:hex[i+1]-'A'+10);
        textbuf[tpos++] = (char)((hi<<4)|lo);
    }
    textbuf[tpos] = 0;
    const char *text = textbuf;
    bool r = hermes_cli_default_soul_is_legacy(text);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("hermes_cli_default_soul_is_legacy");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
