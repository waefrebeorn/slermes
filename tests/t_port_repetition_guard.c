/*
 * t_port_repetition_guard.c — parity harness for src/agent/repetition_guard.c
 * (agent/repetition_guard.py).
 *
 * Reads ONE JSON case per line on stdin (tests/fixtures/repetition_guard.jsonl):
 *   {"kind":"dom","case":"...","text":"..."}
 *     -> {"family":"dom","case":...,"text":...,"line":b,"window":b,
 *         "periodic":b,"dominated":b,"runaway":b}
 * Each detector is graded separately against the live Python function of the
 * same name (n is the text length, exactly as the oracle passes it). A null
 * "text" exercises the non-str / absent branch: every detector is False.
 * Texts are ASCII: the reference measures `len(text)` in characters and this
 * harness in bytes, so a multibyte case would compare two different n.
 */
#include "hermes_json.h"
#include "repetition_guard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void jstr(const char *s) {
    if (!s) { fputs("null", stdout); return; }
    fputc('"', stdout);
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        switch (*p) {
            case '"':  fputs("\\\"", stdout); break;
            case '\\': fputs("\\\\", stdout); break;
            case '\n': fputs("\\n", stdout); break;
            case '\t': fputs("\\t", stdout); break;
            case '\r': fputs("\\r", stdout); break;
            default:
                if (*p < 0x20) printf("\\u%04x", (unsigned)*p);
                else fputc((char)*p, stdout);
        }
    }
    fputc('"', stdout);
}

static void run_case(const char *case_name, const char *text) {
    int line = 0, window = 0, periodic = 0, dominated = 0, runaway = 0;
    if (text) {
        size_t n = strlen(text);
        line = repetition_guard_line_repetition_dominated(text, n);
        window = repetition_guard_window_count_dominated(text, n);
        periodic = repetition_guard_periodic_run_dominated(text, n);
        dominated = repetition_guard_is_repetition_dominated(text);
        runaway = repetition_guard_is_runaway_repetition(text);
    }
    printf("{\"family\":\"dom\",\"case\":");
    jstr(case_name);
    printf(",\"text\":");
    jstr(text);
    printf(",\"line\":%d,\"window\":%d,\"periodic\":%d,\"dominated\":%d,\"runaway\":%d}\n",
           line ? 1 : 0, window ? 1 : 0, periodic ? 1 : 0, dominated ? 1 : 0, runaway ? 1 : 0);
}

int main(void) {
    char line[262144];
    while (fgets(line, sizeof(line), stdin)) {
        size_t L = strlen(line);
        while (L > 0 && (line[L-1] == '\n' || line[L-1] == '\r')) line[--L] = '\0';
        if (!*line || line[0] == '#') continue;
        if (line[0] != '{') { run_case("raw", line); continue; }
        json_t *c = json_parse(line, NULL);
        if (!c || c->type != JSON_OBJECT) {
            if (c) json_free(c);
            run_case("unparsed", line);
            continue;
        }
        json_t *t = json_object_get(c, "text");
        const char *name = json_get_str(c, "case", "");
        if (!t || t->type == JSON_NULL) run_case(name ? name : "", NULL);
        else if (t->type == JSON_STRING) run_case(name ? name : "", t->str_val);
        else run_case(name ? name : "", NULL);
        json_free(c);
    }
    return 0;
}
