/*
 * t_port_command_priority.c — Oracle harness for the pure Telegram menu prioritisation in
 * src/hermes_cli/gateway_command_sanitize.c:
 *   commands_telegram_effective_priority  <- hermes_cli/commands_platforms.py:_telegram_command_menu_config
 *                                            (the priority list half: mode-aware, sanitised, deduped)
 *   commands_prioritize_telegram_menu     <- _prioritize_telegram_menu_candidates (the ordering half)
 *
 * One case per JSONL line: {"cfg": <command_menu object or null>, "entries": [[name, desc, key], ...]}.
 * Answers are named ({"i": n, "priority": [...], "order": [...]}) so the recorder counts them.
 *
 * SCOPE, stated here because it is the honest limit of this harness: cmd_entry_t carries no `source`, so every
 * entry it builds is a CORE entry. The reference applies its default priority table to core candidates only,
 * and resolves configured ranks against the pre-clamp raw name first; with short names raw == final and with
 * all-core entries the two agree. Non-core candidates are NOT measured here.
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
    json_t *cj = json_obj_get(row, "cfg");
    char *cfg = (cj && cj->type != JSON_NULL) ? json_serialize(cj) : strdup("{}");
    json_t *ej = json_obj_get(row, "entries");
    size_t ne = (ej && ej->type == JSON_ARRAY) ? ej->c.count : 0;
    if (ne > MAXN) ne = MAXN;

    cmd_entry_t *entries = calloc(ne ? ne : 1, sizeof(cmd_entry_t));
    if (!entries || !cfg) { free(entries); free(cfg); return; }

    for (size_t i = 0; i < ne; i++) {
        json_t *t = json_get(ej, i);
        const char *name = "", *desc = NULL, *key = NULL;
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

    int npri = 0;
    char **pri = commands_telegram_effective_priority(cfg, &npri);
    printf("{\"i\":%zu,\"priority\":[", idx);
    for (int i = 0; i < npri; i++) {
        if (i) putchar(',');
        emit_json_string(pri[i]);
    }
    fputs("],\"order\":[", stdout);

    commands_prioritize_telegram_menu(entries, (int)ne, cfg);
    for (size_t i = 0; i < ne; i++) {
        if (i) putchar(',');
        emit_json_string(entries[i].name);
    }
    fputs("]}\n", stdout);

    for (int i = 0; i < npri; i++) free(pri[i]);
    free(pri);
    for (size_t i = 0; i < ne; i++) { free(entries[i].description); free(entries[i].key); }
    free(entries);
    free(cfg);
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
