/*
 * t_port_gateway_channel_directory_norm.c — Oracle harness for
 * gateway/channel_directory.py:_normalize_adapter_channels
 * (ported as normalize_adapter_channels).
 *
 * One case per fixture line: {"value": <any JSON>}. The harness serialises the value, calls the port and emits
 * one NAMED answer per case -- {"i": n, "out": [...]} -- because the recorder counts per-case answers and a
 * bare JSON array is not one. stdin or argv[1].
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hermes_gateway_channel_directory.h"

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
                json_t *vj = json_object_get(row, "value");
                char *in = vj ? json_serialize(vj) : strdup("null");
                json_t *out = normalize_adapter_channels(in);
                char *s = out ? json_serialize(out) : strdup("null");
                printf("{\"i\":%zu,\"out\":%s}\n", idx++, s);
                free(s);
                free(in);
                if (out) json_free(out);
                json_free(row);
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
