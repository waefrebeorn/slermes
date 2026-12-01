/*
 * t_port_file_type.c — oracle harness for the PURE file-type detection
 * helpers in src/tools/file_fs_ops.c (ports of tools/file_operations.py
 * _is_image / _is_likely_binary): file_fs_ops_is_image,
 * file_fs_ops_is_likely_binary. Deterministic extension-based checks
 * (extension-only; the C side has no content-sample path).
 *
 * Input protocol (one case per line, tests/fixtures/file_type.jsonl):
 *   {"op":"image","in":"a.png"}      -> {"op":"image","in":"a.png","out":true}
 *   {"op":"binary","in":"a.tar.gz"}  -> {"op":"binary","in":"a.tar.gz","out":true}
 * The bare `image a.png` / `binary a.png` form is still accepted for manual
 * drives. A baked fixture is its own input: feeding an emitted line back in
 * reproduces it byte for byte.
 */

#include "tools/file_fs_ops.h"
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void emit_json_string(const char *s) {
    if (!s) { printf("null"); return; }
    putchar('"');
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        switch (c) {
            case '"':  printf("\\\""); break;
            case '\\': printf("\\\\"); break;
            case '\n': printf("\\n"); break;
            case '\t': printf("\\t"); break;
            default:
                if (c < 0x20) printf("\\u%04x", c);
                else putchar((int)c);
        }
    }
    putchar('"');
}

static void split_kv(const char *line, char *key, size_t ksz, const char **val) {
    size_t i = 0;
    while (*line && *line != ' ' && i + 1 < ksz) key[i++] = *line++;
    key[i] = '\0';
    if (*line == ' ') line++;
    *val = line;
}

static void emit(const char *op, const char *v, bool r) {
    printf("{\"op\":\"%s\",\"in\":", op);
    emit_json_string(v);
    printf(",\"out\":%s}\n", r ? "true" : "false");
}

int main(void) {
    char line[4096];
    while (fgets(line, sizeof(line), stdin)) {
        size_t L = strlen(line);
        while (L > 0 && (line[L-1] == '\n' || line[L-1] == '\r')) line[--L] = '\0';
        if (!*line || line[0] == '#') continue;

        if (line[0] == '{') {
            /* baked-fixture form: the line IS the case */
            json_t *c = json_parse(line, NULL);
            if (!c || c->type != JSON_OBJECT) {
                if (c) json_free(c);
                printf("{\"op\":\"unparsed\",\"raw\":");
                emit_json_string(line);
                printf("}\n");
                continue;
            }
            const char *o = json_get_str(c, "op", "");
            const char *i = json_get_str(c, "in", "");
            const char *v = i ? i : "";
            if (o && strcmp(o, "image") == 0) {
                emit("image", v, file_fs_ops_is_image(v));
            } else if (o && strcmp(o, "binary") == 0) {
                emit("binary", v, file_fs_ops_is_likely_binary(v));
            } else {
                printf("{\"op\":\"unknown\",\"raw\":");
                emit_json_string(o ? o : "");
                printf("}\n");
            }
            json_free(c);
            continue;
        }

        char op[40];
        const char *rest;
        split_kv(line, op, sizeof(op), &rest);
        const char *v = rest[0] ? rest : "";

        if (strcmp(op, "image") == 0) {
            emit("image", v, file_fs_ops_is_image(v));
        } else if (strcmp(op, "binary") == 0) {
            emit("binary", v, file_fs_ops_is_likely_binary(v));
        } else {
            printf("{\"op\":\"unknown\",\"raw\":");
            emit_json_string(line);
            printf("}\n");
        }
    }
    return 0;
}
