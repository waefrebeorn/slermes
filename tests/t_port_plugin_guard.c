/*
 * t_port_plugin_guard.c — parity harness for src/tools/plugin_guard.c
 * (tools/plugin_guard.py).
 *
 * Ops (JSON "ops", argv[1]):
 *   {"kind":"scan","dir":"caseN","name":"my-plugin","source":"owner/repo"}
 * Plugin dir resolves against $ORACLE_FIXDIR (set by the oracle runner).
 * Mirrors tests/sta_oracle_plugin_guard.py; scanned_at is excluded from the
 * envelope (wall-clock, nondeterministic).
 */
#include "hermes_json.h"
#include "plugin_guard.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot read %s\n", path); exit(1); }
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    size_t r = fread(buf, 1, (size_t)n, f); buf[r] = '\0';
    fclose(f);
    return buf;
}

static char *read_stream(FILE *f) {
    size_t cap = 4096, n = 0;
    char *buf = malloc(cap);
    size_t r;
    while ((r = fread(buf + n, 1, cap - n - 1, f)) > 0) {
        n += r;
        if (n + 1 >= cap) { cap *= 2; buf = realloc(buf, cap); }
    }
    buf[n] = '\0';
    return buf;
}

/* Two input shapes are accepted. argv[1] carries ONE {"ops":[...]} document
 * (the shape this harness was written for); stdin carries JSONL, one op object
 * per line, which is what tests/bake_all_oracles.py pipes into every harness.
 * JSONL is wrapped in {"ops":[...]} so the op loop below is unchanged — the
 * fixture is therefore "one op per line" and the harness is still measureable
 * under the sweep instead of reporting a bogus rc 1. */
static char *load_cases(const char *path)
{
    char *raw = path ? read_file(path) : read_stream(stdin);
    if (!raw[0]) { free(raw); return NULL; }
    json_t *probe = json_parse(raw, NULL);
    json_t *pops = probe ? json_object_get(probe, "ops") : NULL;
    if (pops && pops->type == JSON_ARRAY) { json_free(probe); return raw; }
    if (probe) json_free(probe);

    char *wrapped = malloc(strlen(raw) + 64);
    size_t o = 0;
    const char *p = raw;
    int first = 1;
    o += (size_t)sprintf(wrapped, "{\"ops\":[");
    while (*p) {
        const char *e = strchr(p, '\n');
        const char *s = p;
        size_t l = e ? (size_t)(e - p) : strlen(p);
        while (l && (s[0] == ' ' || s[0] == '\t' || s[0] == '\r')) { s++; l--; }
        while (l && (s[l - 1] == ' ' || s[l - 1] == '\t' || s[l - 1] == '\r')) l--;
        if (l) {
            if (!first) wrapped[o++] = ',';
            memcpy(wrapped + o, s, l); o += l; first = 0;
        }
        if (!e) break;
        p = e + 1;
    }
    wrapped[o++] = ']';
    wrapped[o++] = '}';
    wrapped[o] = '\0';
    free(raw);
    return wrapped;
}

int main(int argc, char **argv)
{
    const char *fixdir = getenv("ORACLE_FIXDIR");
    if (!fixdir || !*fixdir) fixdir = ".";
    char *raw = load_cases(argc >= 2 ? argv[1] : NULL);
    if (!raw) { fprintf(stderr, "usage: %s <fixture>\n", argv[0]); return 1; }
    json_t *root = json_parse(raw, NULL);
    if (!root) { fprintf(stderr, "bad fixture\n"); free(raw); return 1; }
    json_t *ops = json_object_get(root, "ops");
    if (ops && ops->type == JSON_ARRAY) {
        for (size_t i = 0; i < json_len(ops); i++) {
            json_t *c = json_get(ops, i);
            const char *kind = json_get_str(c, "kind", "");
            json_t *o = json_new_object();
            /* Echo the op identity so the fixture can be re-baked from the
             * harness's own output (bake --write) without losing its inputs. */
            json_object_set(o, "kind", json_string(kind));
            json_object_set(o, "dir", json_string(json_get_str(c, "dir", "")));
            json_object_set(o, "name", json_string(json_get_str(c, "name", "")));
            json_object_set(o, "source", json_string(json_get_str(c, "source", "")));
            if (strcmp(kind, "scan") == 0) {
                char dir[2048];
                snprintf(dir, sizeof dir, "%s/%s", fixdir,
                         json_get_str(c, "dir", ""));
                pg_plugin_scan_result_t *r = plugin_guard_scan_plugin(
                    dir, json_get_str(c, "source", ""));
                json_t *fa = json_new_array();
                for (int k = 0; k < r->finding_count; k++) {
                    json_t *fo = json_new_object();
                    pg_finding_t *fd = &r->findings[k];
                    json_object_set(fo, "pattern_id",
                                    json_string(fd->pattern_id));
                    json_object_set(fo, "severity", json_string(fd->severity));
                    json_object_set(fo, "category", json_string(fd->category));
                    json_object_set(fo, "file", json_string(fd->file));
                    json_object_set(fo, "line", json_int(fd->line));
                    json_object_set(fo, "match", json_string(fd->match));
                    json_object_set(fo, "description",
                                    json_string(fd->description));
                    json_array_append(fa, fo);
                }
                json_object_set(o, "verdict", json_string(r->verdict));
                json_object_set(o, "trust_level", json_string(r->trust_level));
                json_object_set(o, "summary", json_string(r->summary));
                json_object_set(o, "findings", fa);

                int allow0 = 0, allow1 = 0;
                char reason0[512], reason1[512];
                should_allow_plugin_install(r, 0, &allow0, reason0,
                                            sizeof reason0);
                should_allow_plugin_install(r, 1, &allow1, reason1,
                                            sizeof reason1);
                json_object_set(o, "allowed_null_forced",
                                allow0 == -1 ? json_string("None")
                                             : (allow0 ? json_string("True")
                                                       : json_string("False")));
                json_object_set(o, "reason", json_string(reason0));
                json_object_set(o, "force_allowed",
                                json_bool(allow1 == 1));
                plugin_guard_scan_result_free(r);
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
