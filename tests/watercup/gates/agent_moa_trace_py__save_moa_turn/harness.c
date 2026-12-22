/* gate: wired — mt_save_moa_turn_json file render (ts normalized in render) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"

static void py_dumps_into2(const json_t *v, char *buf, size_t bufsz, size_t *pos);
static void py_append2(char *buf, size_t bufsz, size_t *pos, const char *s) {
    size_t l = strlen(s);
    if (*pos + l >= bufsz) l = bufsz - *pos - 1;
    memcpy(buf + *pos, s, l);
    *pos += l;
    buf[*pos] = '\0';
}
static void py_dumps_into2(const json_t *v, char *buf, size_t bufsz, size_t *pos) {
    if (!v || v->type == JSON_NULL) { py_append2(buf, bufsz, pos, "null"); return; }
    if (v->type == JSON_BOOL) { py_append2(buf, bufsz, pos, v->bool_val ? "true" : "false"); return; }
    if (v->type == JSON_NUMBER) {
        double x = v->num_val;
        char tmp[64];
        if (x == (double)(long long)x && x > -9.0e18 && x < 9.0e18) {
            snprintf(tmp, sizeof(tmp), "%lld", (long long)x);
        } else {
            int prec;
            for (prec = 15; prec <= 17; prec++) {
                snprintf(tmp, sizeof(tmp), "%.*g", prec, x);
                if (strtod(tmp, NULL) == x) break;
            }
        }
        py_append2(buf, bufsz, pos, tmp);
        return;
    }
    if (v->type == JSON_STRING) {
        py_append2(buf, bufsz, pos, "\"");
        for (const unsigned char *q = (const unsigned char *)(v->str_val ? v->str_val : ""); *q; q++) {
            if (*q == '"' || *q == 92) py_append2(buf, bufsz, pos, "\\");
            char one[2] = {(char)*q, '\0'};
            py_append2(buf, bufsz, pos, one);
        }
        py_append2(buf, bufsz, pos, "\"");
        return;
    }
    if (v->type == JSON_ARRAY) {
        py_append2(buf, bufsz, pos, "[");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) py_append2(buf, bufsz, pos, ", ");
            py_dumps_into2(v->c.items[i], buf, bufsz, pos);
        }
        py_append2(buf, bufsz, pos, "]");
        return;
    }
    if (v->type == JSON_OBJECT) {
        py_append2(buf, bufsz, pos, "{");
        for (size_t i = 0; i < v->c.count; i++) {
            if (i) py_append2(buf, bufsz, pos, ", ");
            json_t *ks = json_string(v->c.keys ? v->c.keys[i] : "");
            py_dumps_into2(ks, buf, bufsz, pos);
            json_free(ks);
            py_append2(buf, bufsz, pos, ": ");
            py_dumps_into2(v->c.items[i], buf, bufsz, pos);
        }
        py_append2(buf, bufsz, pos, "}");
        return;
    }
    py_append2(buf, bufsz, pos, "null");
}

extern int mt_save_moa_turn_json(const json_t *fx);

static void run_one(const char *arg) {
    WCUP_BEGIN("mt_save_moa_turn_json");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    char base[1024];
    snprintf(base, sizeof(base), "%s/wc_moasave_%ld_%ld", td, (long)getpid(), counter);
    /* inject base_dir into fx (unless fixture disables tracing) */
    const json_t *en = json_obj_get(fx, "enabled");
    if (!(en && en->type == JSON_BOOL && !en->bool_val))
        json_set(fx, "base_dir", json_string(base));
    int wrote = mt_save_moa_turn_json(fx);
    char out[16384];
    out[0] = '\0';
    if (wrote) {
        const json_t *sv = json_obj_get(fx, "session_id");
        const char *sid = (sv && sv->type == JSON_STRING && sv->str_val && *sv->str_val) ? sv->str_val : "unknown-session";
        char san[512];
        size_t sp = 0;
        for (const unsigned char *q = (const unsigned char *)sid; *q && sp + 1 < sizeof(san); q++) {
            bool ok = (*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z') ||
                      (*q >= '0' && *q <= '9') || *q == '-' || *q == '_' || *q == '.';
            san[sp++] = ok ? (char)*q : '_';
        }
        san[sp] = '\0';
        char path[1400];
        snprintf(path, sizeof(path), "%s/%s.jsonl", base, san);
        FILE *f = fopen(path, "rb");
        if (f) {
            char line[16384];
            if (fgets(line, sizeof(line), f)) {
                json_t *rec = json_parse(line, &err);
                free(err); err = NULL;
                if (rec) {
                    json_set(rec, "ts", json_number(0));
                    size_t pos = 0;
                    py_dumps_into2(rec, out, sizeof(out), &pos);
                    json_free(rec);
                }
            }
            fclose(f);
        }
    }
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("mt_save_moa_turn_json");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
