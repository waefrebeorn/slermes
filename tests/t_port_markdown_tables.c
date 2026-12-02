/* Oracle harness: agent/markdown_tables.py:realign_markdown_tables vs the LIVE Python module.
 *
 * Each fixture line is one case: {"md": "<markdown>", "width": <int or absent>}. The harness realigns the
 * markdown and emits {"i": n, "out": "<realigned>"} per line, so the baker can record per-case answers and
 * count cases the same way it does everywhere else.
 *
 * stdin or argv[1]; the sweep pipes, the baker passes a path.
 */
#include "hermes_json.h"
#include "agent/markdown_tables.h"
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

static void emit_escaped(const char *s)
{
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) {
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

    size_t i = 0;
    char *line = src;
    while (line && *line) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = '\0';
        size_t l = strlen(line);
        if (l && line[l - 1] == '\r') line[l - 1] = '\0';
        if (*line) {
            json_t *row = json_parse(line, NULL);
            if (row && row->type == JSON_OBJECT) {
                const char *md = json_get_str(row, "md", "");
                json_t *wv = json_object_get(row, "width");
                int width = (wv && wv->type == JSON_NUMBER) ? (int)json_number_value(wv) : -1;
                char *out = md_realign_markdown_tables(md, width);
                printf("{\"i\":%zu,\"out\":", i);
                emit_escaped(out ? out : "");
                fputs("}\n", stdout);
                free(out);
                i++;
                json_free(row);
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
