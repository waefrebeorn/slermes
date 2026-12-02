/* t_port_inline_source.c -- Oracle harness for gateway/status_inline_source.py
 * (ported as st_inline_source_flag_index / st_command_line_runs_inline).
 *
 * One case per JSONL line: {"cmd": "python -X utf8 -c src.py ..."}. The command is split exactly as the old
 * hardcoded harness split it (posix=False shlex: whitespace divides, a backslash escapes the next byte, quotes
 * are preserved), and the oracle splits the same way, so the comparison is about the OPTION WALK and not about
 * quoting.
 *
 * Answers are named ({"i": n, "flag": <int|null>, "runs": true|false}) so the recorder counts them, and stdin
 * and argv[1] both work. The cases live in tests/fixtures/inline_source.jsonl: a hardcoded table in the harness
 * could never be discovered by the baker, which is why this area had no expectation.
 *
 * Why the flag index matters: it decides whether a process is an interpreter running inline source, and the
 * trailing argv of such a process is data, not identity. Reading it as a live gateway is #107002.
 */
#include "port_inline_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_all(FILE *f)
{
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (len + 1 >= cap) {
            char *grow = realloc(buf, cap * 2);
            if (!grow) { free(buf); return NULL; }
            buf = grow;
            cap *= 2;
        }
    }
    buf[len] = '\0';
    return buf;
}

static void jstr(const char *s)
{
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) {
        switch (*p) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        default:
            if (*p < 0x20) printf("\\u%04x", *p);
            else putchar(*p);
        }
    }
    putchar('"');
}

/* posix=False shlex: whitespace splits, quotes are PRESERVED as characters. */
static size_t split(const char *s, const char **out, size_t cap)
{
    size_t n = 0;
    const char *p = s;
    while (*p) {
        while (*p == ' ' || *p == '\t')
            p++;
        if (!*p)
            break;
        const char *start = p;
        while (*p && *p != ' ' && *p != '\t') {
            if (*p == '\\' && p[1]) {
                p += 2;
                continue;
            }
            p++;
        }
        if (n < cap)
            out[n] = strndup(start, (size_t)(p - start));
        n++;
    }
    return n;
}

/* Pull the "cmd" string out of {"cmd": "..."} — the fixtures hold no escapes, so the quotes delimit it. */
static char *extract_cmd(const char *line)
{
    const char *key = strstr(line, "\"cmd\"");
    if (!key) return NULL;
    const char *q = strchr(key + 5, '"');
    if (!q) return NULL;
    const char *e = strchr(q + 1, '"');
    if (!e) return NULL;
    size_t len = (size_t)(e - q - 1);
    char *out = malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, q + 1, len);
    out[len] = '\0';
    return out;
}

int main(int argc, char **argv)
{
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    char *src = NULL;
    if (argc >= 2) {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { fprintf(stderr, "cannot read %s\n", argv[1]); return 1; }
        src = read_all(f);
        fclose(f);
    } else {
        src = read_all(stdin);
    }
    if (!src) return 1;

    size_t idx = 0;
    char *line = src;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        size_t l = strlen(line);
        if (l && line[l - 1] == '\r') line[l - 1] = '\0';
        if (*line) {
            char *cmd = extract_cmd(line);
            if (cmd) {
                const char *tok[128];
                size_t n = split(cmd, tok, 128);
                int flag = st_inline_source_flag_index(tok, n);
                int runs = st_command_line_runs_inline(tok, n);
                printf("{\"i\":%zu,\"cmd\":", idx++);
                jstr(cmd);
                if (flag < 0) printf(",\"flag\":null");
                else printf(",\"flag\":%d", flag);
                printf(",\"runs\":%s}\n", runs ? "true" : "false");
                for (size_t k = 0; k < n && k < 128; k++)
                    free((void *)tok[k]);
                free(cmd);
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
