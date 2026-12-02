/*
 * t_port_cli_status_pure.c — Oracle harness for the two pure CLI status helpers:
 *   cli_status_goal_segment   <- hermes_cli/cli_status_bar_mixin.py:CLIStatusBarMixin._status_bar_goal_segment
 *   cli_status_fmt_stash_age  <- ..._fmt_stash_age
 *
 * One case per JSONL line:
 *   {"op": "goal", "snapshot": {...}}
 *   {"op": "age", "delta_secs": N}
 * Answers are named ({"i": n, "out": "..."}) so the recorder counts them; stdin or argv[1].
 *
 * The age op hands the port BOTH ends of the interval, while the reference reads time.monotonic() itself; the
 * oracle patches that clock to the value the harness used, so this measures the formatting thresholds and not
 * the host clock.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libjson/json.h"
#include "port_cli_status_pure.h"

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

/* The status strings carry glyphs (the goal marker, the stash pin). Emit them as \uXXXX escapes so the whole
 * stream stays ASCII: a redirected pipe on Windows decodes with the console code page, which cannot represent
 * U+2299, and the oracle then dies in its own encoder rather than comparing anything. */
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
                json_t *oj = json_obj_get(row, "op");
                const char *op = (oj && oj->type == JSON_STRING && oj->str_val) ? oj->str_val : "";
                if (strcmp(op, "goal") == 0) {
                    json_t *sj = json_obj_get(row, "snapshot");
                    char *snap = sj ? json_serialize(sj) : strdup("{}");
                    char *r = cli_status_goal_segment(snap);
                    printf("{\"i\":%zu,\"out\":", idx++);
                    emit_json_string(r ? r : "");
                    fputs("}\n", stdout);
                    free(r);
                    free(snap);
                } else if (strcmp(op, "age") == 0) {
                    json_t *dj = json_obj_get(row, "delta_secs");
                    double delta = (dj && dj->type == JSON_NUMBER) ? dj->num_val : 60.0;
                    /* Both ends fixed so the age is exactly `delta`: the port takes (stashed_at, now). */
                    double now = 1000000.0;
                    char *r = cli_status_fmt_stash_age(now - delta, now);
                    printf("{\"i\":%zu,\"out\":", idx++);
                    emit_json_string(r ? r : "");
                    fputs("}\n", stdout);
                    free(r);
                } else {
                    printf("{\"i\":%zu,\"out\":null}\n", idx++);
                    fprintf(stderr, "unknown op %s\n", op);
                }
                json_free(row);
            }
        }
        line = nl ? nl + 1 : NULL;
    }
    free(src);
    return 0;
}
