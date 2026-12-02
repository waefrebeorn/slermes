/* Differential harness for src/gateway/dead_targets.c (port of gateway/dead_targets.py).
 *
 * Input: JSONL, one case per line (also accepts a file path as argv[1]; with no
 * argument every non-blank stdin line is a case, which is how the sweep and the
 * baker feed a fixture):
 *   {"c_path":".../c1.json","py_path":".../p1.json",
 *    "seed":"<raw file text written to c_path before the registry opens>"?,
 *    "ops":[{"op":"mark","platform":..,"chat_id":..,"reason":..},
 *           {"op":"clear"|"is_dead"|"is_dead_error_kind",...},
 *           {"op":"reload"}]}
 *
 * Output: one line per case, echoing the inputs plus the port's answer:
 *   {"c_path":...,"py_path":...,"seed":..?,"ops":[...],
 *    "out":{"results":[bool...],"final":{key:{entry without marked_at}}}}
 *
 * `final` is dead_target_all_dead() with `marked_at` stripped: the timestamp is
 * the one nondeterministic field in an entry, so it is the only one dropped.
 * Every case starts from a clean slate (c_path and c_path.tmp are removed, then
 * an optional `seed` is written) so a replay answers the same bytes as the run
 * that baked it. c_path and py_path are separate so the Python oracle never reads
 * a file the C port wrote, nor the C port a file Python wrote.
 *
 * KNOWN DIVERGENCE, measured 2026-12-01 against the live reference (11 cases,
 * 4 mismatches -- all reload-from-disk cases): dead_target_flush_locked() calls
 * rename(tmp, path), and Windows/MinGW rename() fails when the destination
 * already exists, so every flush after the first is silently dropped and a
 * seeded store is never overwritten. Reference: mark/clear persist every time.
 * Fix: util_rename_replace() from src/hermes_cli/fs_replace.c. Proven necessary
 * and sufficient out of tree: the same fixture grades 11 cases / 0 mismatches
 * once only that call is swapped. Do not record .testbin/expected until fixed.
 */
extern const char *gateway_dead_targets_classify_dead_error(const char *error_text);

#include "gateway/dead_targets.h"
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static char *slurp(FILE *f) {
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    for (;;) {
        if (len + 4096 + 1 > cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); return NULL; }
            buf = nb;
        }
        size_t n = fread(buf + len, 1, 4096, f);
        len += n;
        if (n < 4096) break;
    }
    buf[len] = '\0';
    return buf;
}

/* mkdir -p of the two levels a case path can need (dir + its parent). */
static void mkparents(const char *path) {
    char dir[4096];
    snprintf(dir, sizeof(dir), "%s", path);
    char *slash = strrchr(dir, '/');
    if (!slash) return;
    *slash = '\0';
    mkdir(dir, 0700);
    char *slash2 = strrchr(dir, '/');
    if (slash2) { *slash2 = '\0'; mkdir(dir, 0700); }
}

/* Copy `node` dropping `marked_at` from every object value: the only clock in
 * the answer. Entries are otherwise taken verbatim from the port. */
static json_t *strip_marked_at(json_t *node) {
    json_t *out = json_new_object();
    if (!node || node->type != JSON_OBJECT) return out;
    for (size_t i = 0; i < node->c.count; i++) {
        const char *k = node->c.keys[i];
        json_t *v = node->c.items[i];
        if (v && v->type == JSON_OBJECT) {
            json_t *entry = json_new_object();
            for (size_t j = 0; j < v->c.count; j++) {
                const char *ek = v->c.keys[j];
                if (strcmp(ek, "marked_at") == 0) continue;
                json_object_set(entry, ek, json_copy(v->c.items[j]));
            }
            json_object_set(out, k, entry);
        }
    }
    return out;
}

/* One case -> one output line. */
static void run_case(json_t *root, FILE *out) {
    const char *path = json_string_value(json_object_get(root, "c_path"));
    if (!path) path = json_string_value(json_object_get(root, "path"));
    const char *seed = json_string_value(json_object_get(root, "seed"));

    if (path) {
        char tmp[4104];
        snprintf(tmp, sizeof(tmp), "%s.tmp", path);
        remove(tmp);
        remove(path);
        if (seed) {
            mkparents(path);
            FILE *sf = fopen(path, "wb");
            if (sf) { fwrite(seed, 1, strlen(seed), sf); fclose(sf); }
        }
    }

    dead_target_registry_t *r = dead_target_registry_create(path);
    if (!r) { fprintf(out, "{\"out\":{\"error\":\"registry create failed\"}}\n"); return; }

    json_t *results = json_new_array();
    json_t *ops = json_object_get(root, "ops");
    if (ops && ops->type == JSON_ARRAY) {
        for (size_t i = 0; i < ops->c.count; i++) {
            json_t *o = ops->c.items[i];
            const char *op = json_string_value(json_object_get(o, "op"));
            const char *plat = json_string_value(json_object_get(o, "platform"));
            const char *cid = json_string_value(json_object_get(o, "chat_id"));
            const char *reason = json_string_value(json_object_get(o, "reason"));
            bool res = false;
            if (op && strcmp(op, "classify_dead_error") == 0) {
                /* Dead-target classification from an error string; the reference decides this in
                 * classify_dead_error(), so the answer is a kind or null, not a bool. */
                const char *text = json_string_value(json_object_get(o, "text"));
                const char *kd = gateway_dead_targets_classify_dead_error(text);
                json_array_append(results, kd ? json_new_string(kd) : json_new_null());
                continue;
            }
            if (!op) {
                res = false;
            } else if (strcmp(op, "is_dead_error_kind") == 0) {
                res = dead_target_is_dead_error_kind(cid);  /* kind travels in chat_id */
            } else if (strcmp(op, "mark") == 0) {
                res = dead_target_mark_dead(r, plat, cid, reason);
            } else if (strcmp(op, "clear") == 0) {
                res = dead_target_clear(r, plat, cid);
            } else if (strcmp(op, "is_dead") == 0) {
                res = dead_target_is_dead(r, plat, cid);
            } else if (strcmp(op, "reload") == 0) {
                /* Re-open the same path: exercises flush -> load. */
                dead_target_registry_free(r);
                r = dead_target_registry_create(path);
                res = (r != NULL);
                if (!r) { json_array_append(results, json_new_bool(false)); break; }
            }
            json_array_append(results, json_new_bool(res));
        }
    }

    json_t *all = dead_target_all_dead(r);
    json_t *clean = strip_marked_at(all);
    json_free(all);

    json_t *answer = json_new_object();
    json_object_set(answer, "results", json_copy(results));
    json_object_set(answer, "final", clean);

    json_t *rec = json_new_object();
    const char *echo[] = {"c_path", "py_path", "seed", "ops"};
    for (size_t i = 0; i < sizeof(echo) / sizeof(echo[0]); i++) {
        json_t *v = json_object_get(root, echo[i]);
        if (v) json_object_set(rec, echo[i], json_copy(v));
    }
    json_object_set(rec, "out", answer);

    char *line = json_serialize(rec);
    if (line) { fprintf(out, "%s\n", line); free(line); }
    else fprintf(out, "{\"out\":{\"error\":\"serialize failed\"}}\n");

    json_free(rec);
    json_free(results);
    dead_target_registry_free(r);
}

int main(int argc, char **argv) {
    char *src = NULL;
    if (argc >= 2) {
        FILE *f = fopen(argv[1], "rb");
        if (!f) { fprintf(stderr, "cannot open %s\n", argv[1]); return 1; }
        src = slurp(f);
        fclose(f);
    } else {
        /* Fixtures arrive on stdin from both the baker and the native sweep. */
        src = slurp(stdin);
        if (!src || !src[0]) {
            free(src);
            fprintf(stderr, "usage: %s <cases.jsonl>   (or JSONL on stdin)\n", argv[0]);
            return 1;
        }
    }
    if (!src) return 1;

    int rc = 0;
    char *p = src;
    while (*p) {
        char *nl = strchr(p, '\n');
        if (nl) *nl = '\0';
        size_t n = strlen(p);
        if (n && p[n - 1] == '\r') p[n - 1] = '\0';
        if (*p) {
            json_t *root = json_parse(p, NULL);
            if (!root || root->type != JSON_OBJECT) {
                fprintf(stderr, "bad case line: %.60s\n", p);
                rc = 1;
            } else {
                run_case(root, stdout);
                json_free(root);
            }
        }
        if (!nl) break;
        p = nl + 1;
    }

    free(src);
    return rc;
}
