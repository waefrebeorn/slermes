/*
 * t_port_input_sanitize.c — oracle harness for input_sanitize helpers in
 * src/hermes_cli/port_input_sanitize.c (ports of hermes_cli/input_sanitize.py).
 *
 * Input protocol (one case per line, tests/fixtures/input_sanitize.jsonl):
 *   {"case":"esc_wrap","in":"\u001b[200~hi\u001b[201~"}
 *     -> {"case":"esc_wrap","in":...,"strip":...,"collapse":...,"sanitize":...}
 * The value is the text as the helpers see it (UTF-8 bytes, real control
 * characters), which is exactly what the oracle replays. A bare line is still
 * accepted and decodes \e -> ESC and \n -> newline, as the old argv form did.
 * NULL input ("in":null) makes all three helpers return NULL, emitted as null.
 */
#include "port_input_sanitize.h"
#include "hermes_json.h"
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

/* Decode \e -> ESC (0x1b) and \n -> newline, returning a fresh string. */
static char *decode_escapes(const char *s) {
    size_t slen = strlen(s);
    char *out = malloc(slen + 1);
    if (!out) return NULL;
    size_t oi = 0;
    for (size_t i = 0; i < slen; i++) {
        if (s[i] == '\\' && i + 1 < slen) {
            if (s[i+1] == 'e') { out[oi++] = '\x1b'; i++; continue; }
            if (s[i+1] == 'n') { out[oi++] = '\n'; i++; continue; }
        }
        out[oi++] = s[i];
    }
    out[oi] = '\0';
    return out;
}

static void run_case(const char *case_name, const char *text) {
    char *strip = input_sanitize_strip_leaked_bracketed_paste_wrappers(text);
    char *coll  = input_sanitize_collapse_repeated_input_artifacts(text, 4);
    char *san   = input_sanitize_sanitize_user_prompt_text(text);
    printf("{\"case\":");
    jstr(case_name);
    printf(",\"in\":");
    jstr(text);
    printf(",\"strip\":");
    jstr(strip);
    printf(",\"collapse\":");
    jstr(coll);
    printf(",\"sanitize\":");
    jstr(san);
    printf("}\n");
    free(strip); free(coll); free(san);
}

int main(void) {
    char line[65536];
    while (fgets(line, sizeof(line), stdin)) {
        size_t L = strlen(line);
        while (L > 0 && (line[L-1] == '\n' || line[L-1] == '\r')) line[--L] = '\0';
        if (!*line || line[0] == '#') continue;

        if (line[0] == '{') {
            json_t *c = json_parse(line, NULL);
            if (!c || c->type != JSON_OBJECT) {
                if (c) json_free(c);
                run_case("unparsed", line);
                continue;
            }
            json_t *in = json_object_get(c, "in");
            const char *name = json_get_str(c, "case", "");
            if (!in || in->type == JSON_NULL) {
                run_case(name ? name : "", NULL);
            } else if (in->type == JSON_STRING) {
                run_case(name ? name : "", in->str_val);
            } else {
                run_case(name ? name : "", NULL);
            }
            json_free(c);
            continue;
        }
        char *decoded = decode_escapes(line);
        run_case("line", decoded);
        free(decoded);
    }
    return 0;
}
