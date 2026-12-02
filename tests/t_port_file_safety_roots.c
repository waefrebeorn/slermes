/*
 * t_port_file_safety_roots.c — Oracle harness for
 * agent/file_safety.py:get_safe_write_roots
 * (ported to src/agent/file_safety.c as file_safety_get_safe_write_roots).
 *
 * Each fixture line is `roots <value>`: the harness sets HERMES_WRITE_SAFE_ROOT to <value>, calls the port
 * and emits one JSON row {"in": <value>, "roots": <array>}. The reference splits on os.pathsep, which is
 * ';' on Windows and ':' elsewhere -- worth probing, because a port that hardcodes ':' splits a single
 * Windows path containing a drive letter into two pieces and looks perfect on POSIX.
 *
 * Accepts the fixture on stdin (the sweep) or as argv[1] (the baker).
 */
#if !defined(_WIN32)
#define _POSIX_C_SOURCE 200809L
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char *file_safety_get_safe_write_roots(void);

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

static void emit_escaped(const char *s)
{
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == '"' || *p == '\\') printf("\\%c", *p);
        else if (*p == '\n') fputs("\\n", stdout);
        else if (*p == '\r') fputs("\\r", stdout);
        else if (*p == '\t') fputs("\\t", stdout);
        else if (*p < 0x20) printf("\\u%04x", *p);
        else putchar(*p);
    }
    putchar('"');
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

    char *line = src;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        size_t l = strlen(line);
        if (l && line[l - 1] == '\r') line[l - 1] = '\0';
        if (strncmp(line, "roots ", 6) == 0) {
            const char *value = line + 6;
#if defined(_WIN32)
            _putenv_s("HERMES_WRITE_SAFE_ROOT", value);
#else
            setenv("HERMES_WRITE_SAFE_ROOT", value, 1);
#endif
            char *roots = file_safety_get_safe_write_roots();
            fputs("{\"in\":", stdout);
            emit_escaped(value);
            fputs(",\"roots\":", stdout);
            fputs(roots ? roots : "[]", stdout);
            fputs("}\n", stdout);
            free(roots);
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
