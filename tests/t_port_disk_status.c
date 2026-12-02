/*
 * t_port_disk_status.c — parity harness for src/gateway/disk_status.c
 * (gateway/disk_status.py). Reads a JSON fixture (argv[1]) with "ops" and
 * emits one JSON line per op, mirroring tests/sta_oracle_disk_status.py.
 */
#include "disk_status.h"
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot read %s\n", path); exit(1); }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc(n + 1);
    size_t r = fread(buf, 1, n, f); buf[r] = '\0';
    fclose(f);
    return buf;
}

static char *read_stream(FILE *f) {
    size_t cap = 65536, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    for (;;) {
        if (len + 4096 + 1 > cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        size_t rd = fread(buf + len, 1, 4096, f);
        len += rd;
        if (rd < 4096) break;
    }
    buf[len] = 0;
    return buf;
}

int main(int argc, char **argv) {
    /* A fixture PATH or stdin: bake/record pass the file, the sweep feeds the same cases on stdin, and
     * an argv-only harness answers the sweep with a usage line -- read as a DIVERGE on unchanged
     * cases. Both shapes are accepted: {"ops":[...]} and one op per line. */
    char *raw = (argc >= 2) ? read_file(argv[1]) : read_stream(stdin);
    if (!raw) { fprintf(stderr, "cannot read fixture"); return 1; }
    json_t *root = json_parse(raw, NULL);
    if (root && root->type == JSON_ARRAY) {
        json_t *wrapped = json_object();
        json_object_set(wrapped, "ops", root);
        root = wrapped;
    } else if (!root) {
        json_t *arr = json_array();
        char *copy = strdup(raw), *save = NULL;
        char NL[2]; NL[0] = 10; NL[1] = 0;
        for (char *ln = strtok_r(copy, NL, &save); ln; ln = strtok_r(NULL, NL, &save)) {
            char *q = ln;
            while (*q == 32 || *q == 9 || *q == 13) q++;
            if (!*q || *q == 35) continue;
            json_t *one = json_parse(q, NULL);
            if (one) json_append(arr, one);
        }
        free(copy);
        json_t *wrapped = json_object();
        json_object_set(wrapped, "ops", arr);
        root = wrapped;
    }
    if (!root) { fprintf(stderr, "bad fixture"); free(raw); return 1; }
    json_t *ops = json_obj_get(root, "ops");
    if (ops && ops->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(ops); i++) {
            json_t *c = json_get(ops, i);
            const char *kind = json_get_str(c, "kind", "");
            json_t *o = json_object();
            if (strcmp(kind, "classify") == 0) {
                const char *p = classify_disk_pressure(
                    json_obj_get(c, "free"), json_obj_get(c, "total"));
                json_object_set(o, "out", json_string(p));
            } else if (strcmp(kind, "collect") == 0) {
                /* Injected statvfs-style sample (deterministic seam). */
                json_t *total = json_obj_get(c, "total_bytes");
                json_t *freeb = json_obj_get(c, "free_bytes");
                unsigned long long tb = (total && total->type == JSON_NUMBER)
                    ? (unsigned long long)total->num_val : 0;
                unsigned long long fb = (freeb && freeb->type == JSON_NUMBER)
                    ? (unsigned long long)freeb->num_val : 0;
                json_t *status = disk_status_collect_from_usage(
                    tb, fb, tb > fb ? tb - fb : 0);
                json_object_set(o, "out", status);
            } else {
                json_object_set(o, "out", json_new_null());
            }
            char *line = json_dumps(o, 0);
            printf("%s\n", line);
            free(line);
            json_free(o);
        }
    }
    json_free(root);
    free(raw);
    return 0;
}
