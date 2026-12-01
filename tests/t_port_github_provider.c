/*
 * t_port_github_provider.c — oracle harness for the PURE github_provider_for
 * helper in src/skills_hub.c (port of tools/skills_hub.py:github_provider_for).
 * Deterministic string->label lookup (owner/repo, case-insensitive).
 *
 * Input protocol (one case per line, tests/fixtures/github_provider.jsonl):
 *   {"in":"NousResearch/hermes-agent"} -> {"in":"NousResearch/hermes-agent","out":"<label>"}
 * A raw line is still taken as the repo string (manual drives).
 */

#include "hermes_skills_hub.h"
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_json_string(const char *s) {
    if (!s) { printf("null"); return; }
    putchar('"');
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        switch (c) {
            case '"':  printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\n': printf("\\n"); break;
            case '\t': printf("\\t"); break;
            default:
                if (c < 0x20) printf("\\u%04x", c);
                else putchar((int)c);
        }
    }
    putchar('"');
}

static void run_case(const char *repo) {
    const char *out = github_provider_for(repo ? repo : "");
    printf("{\"in\":");
    emit_json_string(repo ? repo : "");
    printf(",\"out\":");
    emit_json_string(out ? out : "");
    printf("}\n");
}

int main(void) {
    char line[4096];
    while (fgets(line, sizeof(line), stdin)) {
        size_t L = strlen(line);
        while (L > 0 && (line[L-1] == '\n' || line[L-1] == '\r')) line[--L] = '\0';
        if (!*line || line[0] == '#') continue;

        if (line[0] == '{') {
            json_t *c = json_parse(line, NULL);
            if (!c || c->type != JSON_OBJECT) {
                if (c) json_free(c);
                printf("{\"in\":");
                emit_json_string(line);
                printf(",\"out\":null}\n");
                continue;
            }
            const char *i = json_get_str(c, "in", "");
            run_case(i ? i : "");
            json_free(c);
            continue;
        }
        run_case(line);
    }
    return 0;
}
