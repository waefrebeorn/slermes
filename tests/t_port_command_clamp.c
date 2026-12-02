/*
 * t_port_command_clamp.c — Oracle harness for hermes_cli/commands_platforms.py:_clamp_command_names
 * (ported as commands_clamp_names in src/cli/gateway_command_sanitize.c).
 *
 * One case per fixture line: {"entries": [[name, desc, key], ...], "reserved": [name, ...]}. The block format
 * this harness used to read could not be discovered by the baker (it joins on *.jsonl), so no expectation could
 * ever be recorded and the area sat in NOORACLE. Answers are named ({"i": n, "kept": [...]}) for the same
 * reason. stdin or argv[1].
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libjson/json.h"
#include "gateway_command_sanitize.h"

#define MAXN 128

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

static void run_case(json_t *row, size_t idx)
{
    json_t *ej = json_obj_get(row, "entries");
    json_t *rj = json_obj_get(row, "reserved");
    size_t ne = (ej && ej->type == JSON_ARRAY) ? ej->c.count : 0;
    size_t nr = (rj && rj->type == JSON_ARRAY) ? rj->c.count : 0;
    if (ne > MAXN) ne = MAXN;
    if (nr > MAXN) nr = MAXN;

    cmd_entry_t *entries = calloc(ne ? ne : 1, sizeof(cmd_entry_t));
    const char **reserved = calloc(nr ? nr : 1, sizeof(char *));
    if (!entries || !reserved) { free(entries); free(reserved); return; }

    for (size_t i = 0; i < ne; i++) {
        json_t *t = json_get(ej, i);
        const char *name = "";
        const char *desc = NULL;
        const char *key = NULL;
        if (t && t->type == JSON_ARRAY) {
            json_t *v;
            if ((v = json_get(t, 0)) && v->type == JSON_STRING && v->str_val) name = v->str_val;
            if ((v = json_get(t, 1)) && v->type == JSON_STRING && v->str_val) desc = v->str_val;
            if ((v = json_get(t, 2)) && v->type == JSON_STRING && v->str_val) key = v->str_val;
        } else if (t && t->type == JSON_STRING && t->str_val) {
            name = t->str_val;
        }
        snprintf(entries[i].name, CMD_NAME_RAW_LIMIT, "%s", name);
        entries[i].description = desc ? strdup(desc) : NULL;
        entries[i].key = key ? strdup(key) : NULL;
    }
    for (size_t i = 0; i < nr; i++) {
        json_t *v = json_get(rj, i);
        reserved[i] = (v && v->type == JSON_STRING && v->str_val) ? v->str_val : "";
    }

    cmd_entry_t *out = calloc(ne + nr + 2, sizeof(cmd_entry_t));
    int dropped = 0;
    int written = 0;
    if (out) {
        written = commands_clamp_names(entries, (int)ne, reserved, (int)nr, out, (int)(ne + nr + 2), &dropped);
        printf("{\"i\":%zu,\"dropped\":%d,\"kept\":[", idx, dropped);
        for (int i = 0; i < written; i++) {
            if (i) putchar(',');
            fputs("{\"name\":", stdout);
            emit_json_string(out[i].name);
            fputs(",\"desc\":", stdout);
            emit_json_string(out[i].description);
            fputs(",\"key\":", stdout);
            emit_json_string(out[i].key);
            putchar('}');
            free(out[i].description);
            free(out[i].key);
        }
        puts("]}");
        free(out);
    }
    for (size_t i = 0; i < ne; i++) {
        free(entries[i].description);
        free(entries[i].key);
    }
    free(entries);
    free(reserved);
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
                run_case(row, idx++);
                json_free(row);
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
