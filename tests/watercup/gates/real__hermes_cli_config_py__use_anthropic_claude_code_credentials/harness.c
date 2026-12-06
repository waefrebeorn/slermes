/* gate: use_anthropic_claude_code_credentials
 * Fixtures "VALUE|EXISTING_CONTENT" ("\\n" = newline). Pack parsed .env dump. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"
extern int cfg_use_anthropic_claude_code_credentials(void);
extern json_t *secretscope_parse_env_text(const char *text);
static void wf(const char *content) {
    FILE *f = fopen(".env", "wb");
    if (!f) return;
    for (const char *p = content; *p; p++) {
        if (p[0] == '\\' && p[1] == 'n') { fputc('\n', f); p++; }
        else fputc(*p, f);
    }
    fclose(f);
}
static char *read_all(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return strdup("");
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)sz + 1);
    size_t n = fread(b, 1, (size_t)sz, f);
    fclose(f);
    b[n] = '\0';
    return b;
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    setenv("HERMES_HOME", ".", 1);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("use_anthropic_claude_code_credentials");
        const char *fix = argv[i];
        const char *bar = strchr(fix, '|');
        char *val = bar ? strndup(fix, (size_t)(bar - fix)) : strdup(fix);
        remove(".env");
        if (bar) wf(bar + 1);
        cfg_use_anthropic_claude_code_credentials();
        char *contents = read_all(".env");
        json_t *parsed = secretscope_parse_env_text(contents);
        char *dump = parsed ? json_dumps_default(parsed) : NULL;
        WCUP_VALSTR(dump ? dump : "NULL");
        free(dump); free(contents); free(val);
        if (parsed) json_free(parsed);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("use_anthropic_claude_code_credentials");
    }
    return 0;
}
