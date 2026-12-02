/*
 * t_port_cua_backend_helpers.c — Oracle harness for
 * tools/computer_use/cua_backend_driver.py:_wsl_windows_path_to_posix
 * (ported as cua_wsl_windows_path_to_posix).
 *
 * The reference decides WSL-ness from the host (hermes_constants.is_wsl()), which a C port cannot ask, so the
 * port takes it as an argument. One case per fixture line: {"value": "<path>", "is_wsl": true|false}. Answers
 * are named ({"i": n, "out": ...}) so the recorder counts them.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libjson/json.h"
#include "cua_backend_helpers.h"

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

static void emit_json_string(const char *s)
{
    if (!s) { fputs("null", stdout); return; }
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        if (*p == '"' || *p == '\\') printf("\\%c", *p);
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

    size_t idx = 0;
    char *line = src;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        size_t l = strlen(line);
        if (l && line[l - 1] == '\r') line[l - 1] = '\0';
        if (*line) {
            json_t *row = json_parse(line, NULL);
            if (row && row->type == JSON_OBJECT) {
                json_t *vj = json_obj_get(row, "value");
                const char *path = (vj && vj->type == JSON_STRING && vj->str_val) ? vj->str_val : "";
                json_t *wj = json_obj_get(row, "is_wsl");
                int is_wsl = 0;
                if (wj) {
                    if (wj->type == JSON_BOOL) is_wsl = wj->bool_val ? 1 : 0;
                    else if (wj->type == JSON_NUMBER) is_wsl = wj->num_val != 0.0;
                }
                char *r = cua_wsl_windows_path_to_posix(path, is_wsl);
                printf("{\"i\":%zu,\"in\":", idx++);
                emit_json_string(path);
                fputs(",\"out\":", stdout);
                emit_json_string(r);
                fputs("}\n", stdout);
                free(r);
                json_free(row);
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
