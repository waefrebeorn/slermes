/*
 * t_port_memory_status.c — parity harness for src/gateway/memory_status.c
 * (gateway/memory_status.py). Reads a JSON fixture (argv[1]) with "ops" and
 * emits one JSON line per op, mirroring tests/sta_oracle_memory_status.py.
 */
#include "memory_status.h"
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libgen.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot read %s\n", path); exit(1); }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc(n + 1);
    size_t r = fread(buf, 1, n, f); buf[r] = '\0';
    fclose(f);
    return buf;
}

/*
 * ── JSONL mode (the oracle's protocol) ──────────────────────────────────────
 * With no fixture argument the harness reads ONE case per stdin line and echoes the case
 * back with its answer:
 *     {"func":"classify","case":"<label>","in":{"a":<avail>,"t":<total>}}  -> "out": <level>
 *     {"func":"mb",      "case":"<label>","in":<kib>}                      -> "mb": <int|-1>
 *     {"func":"parse",   "case":"<label>","in":<ts>}                       -> "epoch": <float|-1>
 * That is what tests/oracle_memory_status.py replays and what tests/bake_all_oracles.py
 * feeds (fixture on stdin). The fixture-file mode in main() stays as-is for the
 * collect/heartbeat trees under tests/oracle/fixtures/memory_status/.
 */
static void jsonl_case(json_t *c, const char *fixdir) {
    const char *func = json_get_str(c, "func", "");
    json_t *in = json_obj_get(c, "in");
    json_t *o = json_object();
    json_object_set(o, "func", json_string(func));
    if (json_obj_get(c, "case"))
        json_object_set(o, "case", json_copy(json_obj_get(c, "case")));
    json_object_set(o, "in", in ? json_copy(in) : json_new_null());
    if (strcmp(func, "classify") == 0) {
        json_t *a = in ? json_obj_get(in, "a") : NULL;
        json_t *t = in ? json_obj_get(in, "t") : NULL;
        json_object_set(o, "out", json_string(classify_pressure(a, t)));
    } else if (strcmp(func, "mb") == 0) {
        long long mb = 0;
        json_object_set(o, "mb", json_number(_mb(in, &mb) ? (double)mb : -1.0));
    } else if (strcmp(func, "parse") == 0) {
        long long es = 0;
        int us = 0;
        double epoch = -1.0;
        if (in && in->type == JSON_STRING && parse_iso(in->str_val, &es, &us))
            epoch = (double)es + (double)us / 1e6;
        json_object_set(o, "epoch", json_number(epoch));
    } else if (strcmp(func, "collect") == 0) {
        const char *sub = in ? json_get_str(in, "home", "") : "";
        char home[4600];
        snprintf(home, sizeof(home), "%s/%s", fixdir, sub);
        json_object_set(o, "out",
                        collect_memory_status(home, in ? json_get_num(in, "now", 0.0) : 0.0));
    } else {
        json_object_set(o, "out", json_new_null());
    }
    char *line = json_dumps(o, 0);
    printf("%s\n", line);
    free(line);
    json_free(o);
}

static void jsonl_mode(const char *fixdir) {
    char line[262144];
    while (fgets(line, sizeof(line), stdin)) {
        if (line[0] != '{') continue;
        json_t *c = json_parse(line, NULL);
        if (!c) continue;
        jsonl_case(c, fixdir);
        json_free(c);
    }
}

int main(int argc, char **argv) {
    /* No fixture argument: JSONL mode, one case per stdin line (the oracle's protocol). */
    if (argc < 2) { jsonl_mode("tests/oracle/fixtures/memory_status"); return 0; }
    /* fixture dir = dirname(argv[1]); collect ops reference subdirs of it */
    char fixdir[4096];
    snprintf(fixdir, sizeof(fixdir), "%s", argv[1]);
    char *d = dirname(fixdir);

    char *raw = read_file(argv[1]);
    json_t *root = json_parse(raw, NULL);
    if (!root) { fprintf(stderr, "bad fixture\n"); free(raw); return 1; }
    json_t *ops = json_obj_get(root, "ops");
    if (ops && ops->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(ops); i++) {
            json_t *c = json_get(ops, i);
            const char *kind = json_get_str(c, "kind", "");
            json_t *o = json_object();
            if (strcmp(kind, "classify") == 0) {
                const char *p = classify_pressure(
                    json_obj_get(c, "avail"), json_obj_get(c, "total"));
                json_object_set(o, "out", json_string(p));
            } else if (strcmp(kind, "collect") == 0) {
                const char *sub = json_get_str(c, "home", "");
                char home[4600];
                snprintf(home, sizeof(home), "%s/%s", d, sub);
                double now = json_get_num(c, "now", 0.0);
                json_t *status = collect_memory_status(home, now);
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
