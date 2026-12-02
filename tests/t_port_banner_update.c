/*
 * t_port_banner_update.c — Oracle harness for hermes_cli/banner.py:_format_update_notice
 * (ported as banner_format_update_notice in src/hermes_cli/banner_pure.c).
 *
 * One case per JSONL line: {"behind": N}. Answers are named ({"i": n, "out": "..."}) so the recorder counts them;
 * stdin or argv[1]. Strings are emitted as \uXXXX escapes so the stream stays ASCII on a cp1252 console.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libjson/json.h"

extern char *banner_format_update_notice(int behind);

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
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        unsigned char c = *p;
        if (c == '"' || c == '\\') { printf("\\%c", c); p++; }
        else if (c < 0x20 || c == 0x7f) { printf("\\u%04x", c); p++; }
        else if (c < 0x80) { putchar(c); p++; }
        else {
            unsigned cp = 0;
            int extra = 0;
            if ((c & 0xE0) == 0xC0) { cp = c & 0x1Fu; extra = 1; }
            else if ((c & 0xF0) == 0xE0) { cp = c & 0x0Fu; extra = 2; }
            else if ((c & 0xF8) == 0xF0) { cp = c & 0x07u; extra = 3; }
            else { printf("\\u%04x", c); p++; continue; }
            p++;
            for (int k = 0; k < extra && (*p & 0xC0) == 0x80; k++, p++) cp = (cp << 6) | (*p & 0x3Fu);
            if (cp > 0xFFFF) {
                unsigned v = cp - 0x10000;
                printf("\\u%04x\\u%04x", 0xD800 | (v >> 10), 0xDC00 | (v & 0x3FF));
            } else {
                printf("\\u%04x", cp);
            }
        }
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
                json_t *bj = json_obj_get(row, "behind");
                int behind = (bj && bj->type == JSON_NUMBER) ? (int)bj->num_val : 0;
                char *r = banner_format_update_notice(behind);
                printf("{\"i\":%zu,\"behind\":%d,\"out\":", idx++, behind);
                emit_json_string(r ? r : "");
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
