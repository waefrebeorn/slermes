/* tests/watercup/wc_fast.c — the water-cup fleet runner in C11.
 *
 * WHY THIS EXISTS
 * ---------------
 * The Python runner spawns one interpreter per gate (wc_run.py --single) and
 * another for the twin. Measured on this box: 0.26s to import the runner's
 * prelude and 0.3-0.6s to spawn a twin, per gate, for 6,231 gates. Nearly all of
 * that is process setup, not measurement.
 *
 * This runner does the same job with the interpreter count reduced to ONE PER
 * CHUNK of gates. It parses gate.json with libjson, executes the prebuilt
 * harness binaries in parallel worker threads, asks a single long-lived Python
 * process for every twin answer in that chunk, and compares the cups. The only
 * Python left in the loop is the LIVE function itself, which is the reference
 * the port is measured against -- it cannot be anything else.
 *
 * USAGE
 *   WATERCUP_PYTHON=<quarry venv python> wc_fast --repo <checkout> \
 *       --gates <file: one gate name per line> [--workers N] [--out results.jsonl]
 *
 * Gate directories must already have a built harness at tests/watercup/build/<name>
 * -- byte-identical to what wc_run.py builds. --build is deliberately absent so
 * this tool never invents a different compile than the reference runner.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <ctype.h>

#include "json.h"

#ifdef _WIN32
#include <windows.h>
#define PATHSEP '\\'
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#define PATHSEP '/'
#endif

#define MAX_GATES 24000
#define MAX_INPUTS 16
#define MAX_CUP 64
#define MAX_PATH_LEN 1024
#define MAX_CHUNKS 64

typedef struct {
    char name[160];
    char c_fn[96];
    char twin[MAX_PATH_LEN];
    char cls[32];
    char *inputs_json;   /* heap: serialized inputs (pool of gate_t is static) */
    char *argv[MAX_INPUTS];
    char *argv_pool;     /* heap pool backing argv strings */
    char cup_label[128];   /* WCUP_BEGIN("...") from the harness: the cup seed */
    int  ninputs;
    int  refixtured;       /* inputs came from inputs_alt.json */
} gate_t;

typedef struct {
    int  ok;
    int  mismatches;
    char verdict[40];
    double elapsed;
} result_t;

typedef struct {
    int idx;
    int start;
    int count;
} chunk_t;

static char g_repo[MAX_PATH_LEN];
static char g_build[MAX_PATH_LEN];
static char g_gates[MAX_PATH_LEN];
static char g_python[MAX_PATH_LEN];
static const char *g_python_arg = NULL;
static char g_twin_server[MAX_PATH_LEN];

static gate_t  g_gate[MAX_GATES];
static result_t g_result[MAX_GATES];
static char    g_answer[MAX_GATES][4096];
static unsigned char g_defect[MAX_GATES]     /* the gate cannot measure a value */;
static unsigned char g_gone[MAX_GATES]       /* the quarry deleted this target */;
static unsigned char g_twin_error[MAX_GATES];   /* 1 = the twin itself raised */
static char    g_twin_msg[MAX_GATES][192];      /* the raise text, so the verdict can name it */
static int g_case_errors[MAX_GATES];            /* inputs the LIVE fn raised on */
static unsigned char g_structural[MAX_GATES];   /* 1 = the live fn returns a container */
static unsigned long long g_raised[MAX_GATES];  /* bit i = the reference raised on input i */

/* ---------------------------------------------------------------- helpers */

static void die(const char *msg) { fprintf(stderr, "wc_fast: %s\n", msg); exit(2); }

static void path_join(char *out, size_t sz, const char *a, const char *b) {
    snprintf(out, sz, "%s%c%s", a, PATHSEP, b);
}

static bool dir_exists(const char *p) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return stat(p, &st) == 0 && S_ISDIR(st.st_mode);
#endif
}

static bool file_exists(const char *p) {
#ifdef _WIN32
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
#else
    struct stat st;
    return stat(p, &st) == 0 && S_ISREG(st.st_mode);
#endif
}

static double now_s(void) {
    struct timespec ts;
    timespec_get(&ts, TIME_UTC);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/* Run a command, capture stdout into `out`. CreateProcess directly on Windows:
 * _popen would put cmd.exe between us and every harness (~20ms per gate). */
static int g_timeout_s = 60;   /* 60-second rule: no gate may run longer */

static int run_capture(char *const argv[], char *out, size_t outsz) {
#ifdef _WIN32
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE rd = NULL, wr = NULL;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return -1;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    char cmdline[16384];
    size_t off = 0;
    cmdline[0] = '\0';
    for (int i = 0; argv[i] && off + 2 < sizeof cmdline; i++) {
        /* Windows argument quoting, not a naive pair of quotes: a JSON fixture such
         * as {"name": "default", "display_name": "Work"} contains quotes of its own,
         * and wrapping it without escaping them makes the command line parser split
         * it into several arguments -- measured: 8 inputs became 13 argv entries, the
         * harness printed 13 cups, and the gate reported ARITY (or a mismatch against
         * cups from arguments that were never inputs). */
        if (off + 1 >= sizeof cmdline) break;
        cmdline[off++] = '"';
        for (const char *q = argv[i]; *q && off + 3 < sizeof cmdline; q++) {
            int bs = 0;
            while (*q == '\\') { bs++; q++; if (!*q) break; }
            if (!*q) {                      /* trailing backslashes before the quote */
                for (int k = 0; k < 2 * bs && off + 3 < sizeof cmdline; k++) cmdline[off++] = '\\';
                break;
            }
            if (*q == '"') {
                for (int k = 0; k <= 2 * bs && off + 3 < sizeof cmdline; k++) cmdline[off++] = '\\';
                if (off + 2 < sizeof cmdline) cmdline[off++] = '\"';
            } else {
                for (int k = 0; k < bs && off + 3 < sizeof cmdline; k++) cmdline[off++] = '\\';
                cmdline[off++] = *q;
            }
        }
        if (off + 2 < sizeof cmdline) { cmdline[off++] = '"'; cmdline[off++] = ' '; }
        cmdline[off] = '\0';
    }

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si);
    memset(&pi, 0, sizeof pi);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = wr;
    si.hStdError = wr;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    if (!CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                        NULL, NULL, &si, &pi)) {
        CloseHandle(rd);
        CloseHandle(wr);
        return -1;
    }
    CloseHandle(wr);
    size_t used = 0;
    /* Read with a deadline instead of blocking on ReadFile. A child that never writes
     * and never exits (a harness doing a network call, a twin booting a server) made
     * ReadFile wait forever, so the timeout below was never reached: one gate could
     * hang the whole sweep -- measured, 75 gates, 600 s, zero verdicts written. */
    DWORD deadline = GetTickCount() + (DWORD)g_timeout_s * 1000;
    int why = 0;
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(rd, NULL, 0, NULL, &avail, NULL)) { why = 1; break; }
        if (avail) {
            char discard[4096];
            DWORD got_n = 0;
            size_t space = outsz - 1 - used;
            if (space) {
                DWORD want = (DWORD)(avail < space ? avail : space);
                if (!ReadFile(rd, out + used, want, &got_n, NULL) || got_n == 0) { why = 1; break; }
                used += got_n;
            } else {
                DWORD want = avail < sizeof discard ? avail : (DWORD)sizeof discard;
                if (!ReadFile(rd, discard, want, &got_n, NULL) || got_n == 0) { why = 1; break; }
            }
            continue;
        }
        if (WaitForSingleObject(pi.hProcess, 25) == WAIT_OBJECT_0) {
            if (!PeekNamedPipe(rd, NULL, 0, NULL, &avail, NULL) || avail == 0) { why = 0; break; }
            continue;
        }
        if (GetTickCount() > deadline) { why = 2; break; }
    }
    out[used] = '\0';
    /* A twin that boots a gateway or supervises a child never returns on its
     * own; the Python runner isolates every gate for exactly this reason. Here a
     * chunk is one process, so a hang costs the gates still queued behind it --
     * bounded by this deadline instead of the whole fleet. */
    bool timed_out = (why == 2);
    if (!timed_out)
        timed_out = (WaitForSingleObject(pi.hProcess, (DWORD)g_timeout_s * 1000) == WAIT_TIMEOUT);
    if (timed_out) {
        TerminateProcess(pi.hProcess, 124);
        WaitForSingleObject(pi.hProcess, 5000);
    }
    DWORD rc = 0;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    CloseHandle(rd);
    return timed_out ? -2 : (int)rc;
#else
    (void)argv; (void)out; (void)outsz;
    return -1;
#endif
}

static bool cup_from_line(const char *line, char *cup, size_t cz) {
    const char *p = line;
    while (*p && !isxdigit((unsigned char)*p)) p++;
    size_t n = 0;
    while (isxdigit((unsigned char)p[n]) && n < cz - 1) n++;
    if (n != 16) return false;
    memcpy(cup, p, n);
    cup[n] = '\0';
    return true;
}

/* ------------------------------------------------------------ gate loading */

static void json_to_argv(json_t *inputs, gate_t *g) {
    size_t n = json_len(inputs);
    g->ninputs = 0;
    /* Heap pool backing the argv strings. Fixed 512-byte slots silently
     * truncated long fixtures (measured: 30-message digest inputs reached
     * harnesses as severed JSON and answered count:0 while twins answered
     * correctly -- 6 mismatches on one gate). The pool lives for the
     * process lifetime; wc_fast never unloads a gate. */
    size_t need = 1;
    for (size_t i = 0; i < n && i < MAX_INPUTS; i++) {
        json_t *v = json_get(inputs, i);
        if (v && v->type == JSON_STRING && v->str_val) need += strlen(v->str_val) + 1;
        else need += 32;
    }
    g->argv_pool = (char *)malloc(need);
    if (!g->argv_pool) return;
    char *cursor = g->argv_pool;
    for (size_t i = 0; i < n && g->ninputs < MAX_INPUTS; i++) {
        json_t *v = json_get(inputs, i);
        char tmp[64];
        const char *src;
        if (!v) src = "";
        else if (v->type == JSON_STRING) src = v->str_val ? v->str_val : "";
        else if (v->type == JSON_BOOL) {
            /* A JSON bool is a boolean, not the word "True". The C harness parses
             * its argv with strtod/strtol, and BOTH give 0 for "True" and "False" --
             * so every boolean fixture reached the port as false while the twin
             * received a real bool. That is why gates whose parameter is a bool
             * could never agree: measured on status.check_mark, where C answered
             * the false glyph for both inputs. */
            snprintf(tmp, sizeof tmp, "%s", v->bool_val ? "1" : "0");
            src = tmp;
        }
        else if (v->type == JSON_NUMBER) {
            double d = v->num_val;
            /* Python's str(): an integral value prints without a fraction. */
            if (d == (double)(long long)d && d > -1e15 && d < 1e15)
                snprintf(tmp, sizeof tmp, "%lld", (long long)d);
            else
                snprintf(tmp, sizeof tmp, "%.17g", d);
            src = tmp;
        } else if (v->type == JSON_NULL) src = "None";
        else src = "";
        size_t len = strlen(src);
        memcpy(cursor, src, len + 1);
        g->argv[g->ninputs++] = cursor;
        cursor += len + 1;
    }
}


/* The cup is seeded with the label the HARNESS passes to WCUP_BEGIN, not with the
 * twin's C_FN -- they differ in 6,185 of the 22,623 gates (a generated twin often
 * carries a mangled name, or "numeric", or "gate"). wc_run.py already reads the
 * label out of the harness; wc_fast did not, so every one of those gates could only
 * ever answer MISMATCH whatever the port did. */
static void read_cup_label(const char *gate_dir, gate_t *g) {
    g->cup_label[0] = '\0';
    char hc[MAX_PATH_LEN];
    path_join(hc, sizeof hc, gate_dir, "harness.c");
    FILE *hf = fopen(hc, "rb");
    if (!hf) return;
    char line[1024];
    while (fgets(line, sizeof line, hf)) {
        char *p = strstr(line, "WCUP_BEGIN(\"");
        if (!p) continue;
        p += strlen("WCUP_BEGIN(\"");
        char *q = strchr(p, '"');
        if (!q) continue;
        size_t n = (size_t)(q - p);
        if (n >= sizeof g->cup_label) n = sizeof g->cup_label - 1;
        memcpy(g->cup_label, p, n);
        g->cup_label[n] = '\0';
        break;
    }
    fclose(hf);
}

static bool load_gate(const char *name, gate_t *g) {
    char dir[MAX_PATH_LEN], gj[MAX_PATH_LEN];
    path_join(dir, sizeof dir, g_gates, name);
    path_join(gj, sizeof gj, dir, "gate.json");
    FILE *f = fopen(gj, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0 || sz > (4 << 20)) { fclose(f); return false; }
    char *buf = (char *)malloc((size_t)sz + 1);
    if (!buf) { fclose(f); return false; }
    size_t rd = fread(buf, 1, (size_t)sz, f);
    buf[rd] = '\0';
    fclose(f);

    json_t *root = json_parse(buf, NULL);
    free(buf);
    if (!root || root->type != JSON_OBJECT) { if (root) json_free(root); return false; }

    snprintf(g->name, sizeof g->name, "%s", name);
    json_t *c_fn = json_obj_get(root, "c_fn");
    json_t *twin = json_obj_get(root, "twin");
    json_t *cls = json_obj_get(root, "classification");
    json_t *inputs = json_obj_get(root, "inputs");
    if (!c_fn || c_fn->type != JSON_STRING || !inputs || inputs->type != JSON_ARRAY) {
        json_free(root);
        return false;
    }
    snprintf(g->c_fn, sizeof g->c_fn, "%s", c_fn->str_val);
    snprintf(g->cls, sizeof g->cls, "%s",
             (cls && cls->type == JSON_STRING) ? cls->str_val : "legacy");

    if (twin && twin->type == JSON_STRING)
        snprintf(g->twin, sizeof g->twin, "%s", twin->str_val);
    else
        path_join(g->twin, sizeof g->twin, dir, "twin.py");

    /* A refixtured gate carries inputs_alt.json beside gate.json: the original five
     * generic scalars produced one cup for every input, so the gate could not say
     * anything. wc_refixture writes the alternative; gate.json stays as authored
     * until someone accepts it by moving the file over. */
    char altp[MAX_PATH_LEN];
    path_join(altp, sizeof altp, dir, "inputs_alt.json");
    FILE *altf = fopen(altp, "rb");
    if (altf) {
        char raw[8192];
        size_t got = fread(raw, 1, sizeof raw - 1, altf);
        raw[got] = '\0';
        fclose(altf);
        json_t *alt = json_parse(raw, NULL);
        if (alt && alt->type == JSON_ARRAY && json_len(alt) >= 2) {
            inputs = alt;
            g->refixtured = 1;
        } else if (alt) {
            json_free(alt);
        }
    }
    json_to_argv(inputs, g);
    char *ser = json_serialize(inputs);
    g->inputs_json = ser ? ser : strdup("[]");
    read_cup_label(dir, g);
    if (g->refixtured) json_free((json_t *)inputs);
    json_free(root);
    return true;
}

static bool is_informative(const char *name) {
    char dir[MAX_PATH_LEN], gj[MAX_PATH_LEN];
    path_join(dir, sizeof dir, g_gates, name);
    path_join(gj, sizeof gj, dir, "gate.json");
    FILE *f = fopen(gj, "rb");
    if (!f) return false;
    char buf[8192];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    buf[n] = '\0';
    fclose(f);
    return strstr(buf, "\"informative\": false") == NULL;
}

static int load_gate_list(const char *file, char names[][160], int cap) {
    FILE *f = fopen(file, "rb");
    if (!f) return 0;
    int n = 0;
    char line[256];
    while (fgets(line, sizeof line, f) && n < cap) {
        size_t L = strlen(line);
        while (L && (line[L - 1] == '\n' || line[L - 1] == '\r')) line[--L] = '\0';
        if (!L || line[0] == '#') continue;
        snprintf(names[n], 160, "%s", line);
        n++;
    }
    fclose(f);
    return n;
}

/* ---------------------------------------------------------------- phases */

static void run_chunk_twins(chunk_t *c) {
    char req[MAX_PATH_LEN], res[MAX_PATH_LEN];
    snprintf(req, sizeof req, "%s%c_wcfast_req_%d.tsv", g_build, PATHSEP, c->idx);
    snprintf(res, sizeof res, "%s%c_wcfast_res_%d.tsv", g_build, PATHSEP, c->idx);
    FILE *rf = fopen(req, "wb");
    if (!rf) return;
    for (int i = 0; i < c->count; i++) {
        gate_t *g = &g_gate[c->start + i];
        fprintf(rf, "%s\t%s\t%s\t%s\n", g->name, g->twin,
                g->cup_label[0] ? g->cup_label : g->c_fn, g->inputs_json);
    }
    fclose(rf);
    char *argv[6];
    argv[0] = g_python;
    argv[1] = g_twin_server;
    argv[2] = "--batch";
    argv[3] = req;
    argv[4] = res;
    argv[5] = NULL;
    char sink[512];
    int rrc = run_capture(argv, sink, sizeof sink);
    if (getenv("WCFAST_DEBUG")) {
        /* The whole point of this dump: with one gate in the chunk the twin answers never arrive,
         * and every single-gate run -- which is what `fast.sh gate NAME` does -- reported TWIN
         * TIMEOUT for gates that measure MATCH in a two-gate chunk. The sink is where the reason
         * shows up. */
        fprintf(stderr, "  TWIN rc=%d py=%s res=%s sink=%.300s\n", rrc, g_python, res, sink);
        FILE *chk = fopen(res, "rb");
        long sz = -1;
        if (chk) { fseek(chk, 0, SEEK_END); sz = ftell(chk); fclose(chk); }
        fprintf(stderr, "  TWIN res_present=%d size=%ld\n", chk != NULL, sz);
        fprintf(stderr, "  TWIN first_gate=[%s] count=%d\n", g_gate[c->start].name, c->count);
        if (1) {
            FILE *rf2 = fopen(res, "rb");
            if (rf2) {
                char head[256] = {0};
                size_t got = fread(head, 1, sizeof head - 1, rf2);
                head[got] = 0;
                fclose(rf2);
                fprintf(stderr, "  TWIN res_head=%.200s\n", head);
            }
        }
    }
    remove(req);
}

static void collect_answers(chunk_t *c) {
    char res[MAX_PATH_LEN];
    snprintf(res, sizeof res, "%s%c_wcfast_res_%d.tsv", g_build, PATHSEP, c->idx);
    FILE *rf = fopen(res, "rb");
    if (!rf) return;
    char line[16384];
    while (fgets(line, sizeof line, rf)) {
        char *tab = strchr(line, '\t');
        if (!tab) continue;
        *tab = '\0';
        int gi = -1;
        for (int i = 0; i < c->count; i++) {
            if (!strcmp(g_gate[c->start + i].name, line)) { gi = c->start + i; break; }
        }
        if (gi < 0) continue;
        char *cups = strstr(tab + 1, "\"cups\": [");
        if (!cups) {
            /* {"error": ...}: the LIVE function raised, or the twin is stale.
             * That is a gate defect, not a port defect, and it must not be
             * reported as a mismatch -- 97 of the informative gates are this. */
            if (strstr(tab + 1, "\"defect\"")) { g_defect[gi] = 1; continue; }
            if (strstr(tab + 1, "\"gone\"")) { g_gone[gi] = 1; continue; }
            if (strstr(tab + 1, "\"error\"")) {
                g_twin_error[gi] = 1;
                /* {"error": "RuntimeError: ..."} -- keep the text. "TWIN TIMEOUT" for a twin that
                 * answered instantly with a raise is a lie that sends you to the wrong file. */
                const char *q = strstr(tab + 1, "\"error\": \"");
                if (q) {
                    q += 10;
                    size_t k = 0;
                    while (*q && *q != '"' && k + 1 < sizeof g_twin_msg[0]) g_twin_msg[gi][k++] = *q++;
                    g_twin_msg[gi][k] = 0;
                }
            }
            continue;
        }
        cups += 9;
        char *end = strchr(cups, ']');
        if (!end) continue;
        char saved_end = *end;
        *end = '\0';
        size_t k = 0;
        for (char *q = cups; *q && k < sizeof g_answer[0] - 1; q++)
            if (*q != '"' && *q != ' ' && *q != '\r' && *q != '\n')
                g_answer[gi][k++] = *q;
        g_answer[gi][k] = '\0';
        /* The driver also ships which inputs the LIVE function raised on. Without it a
         * fixture that raises on EVERY input hashes to one constant cup, and that reads
         * as "the twin is blind" -- or worse, as NON-DISCRIMINATING. The truth is the
         * fixture cannot drive the Python side at all (object-typed parameters, a
         * receiver that must be built, a signature of three). The closing bracket was
         * temporarily NULled to cut the cup list out, so put it back before parsing. */
        *end = saved_end;
        json_t *env = json_parse(tab + 1, NULL);
        if (env) {
            json_t *ce = json_obj_get(env, "case_errors");
            if (ce && ce->type == JSON_ARRAY) {
                g_case_errors[gi] = (int)json_len(ce);
                /* Which inputs, not just how many: a case the reference REFUSED cannot be
                 * compared (C converts "" to 0.0 where Python raises), and counting it as a
                 * mismatch reports the harness's conversion as a port divergence. */
                for (size_t k = 0; k < json_len(ce); k++) {
                    json_t *e = json_get(ce, k);
                    json_t *ix = (e && e->type == JSON_ARRAY) ? json_get(e, 0) : NULL;
                    if (ix && ix->type == JSON_NUMBER) {
                        int idx = (int)ix->num_val;
                        if (idx >= 0 && idx < 64) g_raised[gi] |= (1ULL << idx);
                    }
                }
            }
            const char *shape = json_get_str(env, "shape", "");
            if (!strcmp(shape, "tuple") || !strcmp(shape, "list") ||
                !strcmp(shape, "dict") || !strcmp(shape, "set"))
                g_structural[gi] = 1;
            json_free(env);
        }
    }
    fclose(rf);
    remove(res);
}

static _Thread_local char g_out[262144];

static void compare_gate_impl(gate_t *g, result_t *r);   /* forward */

/* A refixture is only worth keeping if it made the gate able to say something. An
 * inputs_alt.json whose verdict is still TWIN BLIND / ARITY / PY TARGET GONE changed
 * the fixture without changing what can be measured -- and because wc_fast prefers the
 * alt file over gate.json, keeping it silently rewrites what every later run tests.
 * --trial-alts is the accept gate: write the file, run it, delete it unless the answer
 * became informative. */
static int g_trial_alts = 0;

static bool verdict_is_informative(const char *v) {
    return !strcmp(v, "MATCH") || !strcmp(v, "MISMATCH");
}

static void compare_gate(gate_t *g, result_t *r) {
    compare_gate_impl(g, r);
    if (!g_trial_alts || !g->refixtured || verdict_is_informative(r->verdict)) return;
    char dir[MAX_PATH_LEN], altp[MAX_PATH_LEN];
    path_join(dir, sizeof dir, g_gates, g->name);
    path_join(altp, sizeof altp, dir, "inputs_alt.json");
    if (remove(altp) == 0)
        fprintf(stderr, "  alt REJECTED %s (verdict %s: the fixture moved the gate off gate.json without making it comparable)\n",
                g->name, r->verdict);
}

static void compare_gate_impl(gate_t *g, result_t *r) {
    double t0 = now_s();
    char exe[MAX_PATH_LEN];
    path_join(exe, sizeof exe, g_build, g->name);
    if (!file_exists(exe)) {
        /* wc_run.py writes <name>.exe on Windows; accept either spelling. */
        snprintf(exe, sizeof exe, "%s%c%s.exe", g_build, PATHSEP, g->name);
    }
    if (!file_exists(exe)) {
        snprintf(r->verdict, sizeof r->verdict, "NO HARNESS");
        r->ok = 0;
        return;
    }
    char *argv[MAX_INPUTS + 4];
    int n = 0;
    argv[n++] = exe;
    argv[n++] = g->c_fn;
    for (int i = 0; i < g->ninputs; i++) argv[n++] = g->argv[i];
    argv[n] = NULL;

    g_out[0] = '\0';
    if (getenv("WCFAST_DEBUG"))
        fprintf(stderr, "  RUN %s (argc=%d)\n", exe, n);
    if (run_capture(argv, g_out, sizeof g_out) != 0) {
        snprintf(r->verdict, sizeof r->verdict, "HARNESS FAIL");
        r->ok = 0;
        r->elapsed = now_s() - t0;
        return;
    }

    if (getenv("WCFAST_DEBUG")) {
        int lines = 0;
        for (const char *q = g_out; *q; q++) if (*q == '\n') lines++;
        fprintf(stderr, "  OUT %d bytes, %d newlines: %.200s\n",
                (int)strlen(g_out), lines, g_out);
    }
    char c_cups[MAX_INPUTS][MAX_CUP];
    int nc = 0;
    char *save = NULL;
    for (char *line = strtok_r(g_out, "\r\n", &save); line && nc < MAX_INPUTS;
         line = strtok_r(NULL, "\r\n", &save)) {
        if (cup_from_line(line, c_cups[nc], MAX_CUP)) nc++;
    }

    char py_cups[MAX_INPUTS][MAX_CUP];
    int np = 0;
    const char *csv = g_answer[(int)(g - g_gate)];
    if (g_defect[(int)(g - g_gate)]) {
        /* The Python side handed back something a cup cannot describe (a generator
         * or contextmanager). Reporting MISMATCH would send someone to the port for
         * a gate that cannot measure anything. */
        snprintf(r->verdict, sizeof r->verdict, "GATE DEFECT");
        r->ok = 0;
        r->elapsed = now_s() - t0;
        return;
    }
    if (g_gone[(int)(g - g_gate)]) {
        /* The quarry deleted the function this gate names. That is neither a port
         * defect nor a gate defect -- the gate is obsolete, and calling it MISMATCH
         * sends you hunting a bug in C that cannot exist. Checked before the empty
         * answer, because a gone target produces no cups by design. */
        snprintf(r->verdict, sizeof r->verdict, "PY TARGET GONE");
        r->ok = 0;
        r->elapsed = now_s() - t0;
        return;
    }
    if (g_twin_error[(int)(g - g_gate)]) {
        /* Checked before the empty-answer case: a twin that answers {"error": ...} immediately
         * has run, and reporting TWIN TIMEOUT blames the clock for an exception. */
        int gi_te = (int)(g - g_gate);
        if (g_twin_msg[gi_te][0])
            snprintf(r->verdict, sizeof r->verdict, "TWIN ERROR %.22s", g_twin_msg[gi_te]);
        else
            snprintf(r->verdict, sizeof r->verdict, "TWIN ERROR");
        r->ok = 0;
        r->elapsed = now_s() - t0;
        return;
    }
    if (!*csv) {
        /* No twin answer: the chunk's Python process was killed at the deadline
         * before it reached this gate. Saying TIMEOUT is honest; calling it a
         * mismatch would blame the port for a hung neighbour. */
        snprintf(r->verdict, sizeof r->verdict, "TWIN TIMEOUT");
        r->ok = 0;
        r->elapsed = now_s() - t0;
        return;
    }
    if (*csv) {
        const char *p = csv;
        while (*p && np < MAX_INPUTS) {
            size_t k = 0;
            while (*p && *p != ',' && k < MAX_CUP - 1) py_cups[np][k++] = *p++;
            py_cups[np][k] = '\0';
            np++;
            if (*p == ',') p++;
        }
    }

    r->mismatches = 0;
    if (np != nc) {
        if (getenv("WCFAST_DEBUG"))
            fprintf(stderr, "  ARITY gate=%s ninputs=%d c_cups=%d py_cups=%d answer=\"%s\"\n",
                    g->name, g->ninputs, nc, np, csv);
        r->ok = 0;
        snprintf(r->verdict, sizeof r->verdict, "ARITY");
        r->elapsed = now_s() - t0;
        return;
    }
    int gi_ce = (int)(g - g_gate);
    int refused = 0;
    for (int i = 0; i < nc; i++) {
        if (i < 64 && ((g_raised[gi_ce] >> i) & 1ULL)) { refused++; continue; }
        if (strcmp(c_cups[i], py_cups[i]) != 0) r->mismatches++;
    }

    /* Every case raised in the LIVE function: the fixture never reached an answer, so
     * no comparison here means anything. Calling it MISMATCH sends someone to the port;
     * calling it TWIN BLIND blames the twin; both are wrong and both were happening. */
    if (nc > 0 && g_case_errors[gi_ce] >= nc) {
        r->ok = 0;
        snprintf(r->verdict, sizeof r->verdict, "FIXTURE UNFIT");
        r->elapsed = now_s() - t0;
        return;
    }
    if (getenv("WCFAST_DEBUG")) {
        /* Positional dump: which input disagreed, and what each side said. */
        for (int i = 0; i < nc; i++)
            fprintf(stderr, "  [%d] in=%s C=%s Py=%s%s\n", i, i < g->ninputs ? g->argv[i] : "?",
                    c_cups[i], py_cups[i],
                    strcmp(c_cups[i], py_cups[i]) ? "  <-- DIFF" : "");
    }
    if (r->mismatches == 0) {
        /* Equal cups are only EVIDENCE when the fixture moves the answer. A gate
         * whose five inputs all produce one cup agrees no matter what the port
         * does; calling that MATCH overstates parity, which is the failure mode
         * this whole harness exists to avoid. Same bucket as the Python runner. */
        int varies = (nc < 2);
        for (int i = 1; i < nc; i++)
            if (strcmp(c_cups[i], c_cups[0]) != 0) { varies = 1; break; }
        r->ok = 0;
        if (refused > 0 && varies) {
            /* Every case the reference answered agrees; the rest are inputs it REFUSED
             * (a raise), where C's conversion still produced a value. That is agreement on
             * what could be compared, and the count says how much was left out. */
            snprintf(r->verdict, sizeof r->verdict, "MATCH REFUSED%d", refused);
            r->ok = 1;
        } else {
            snprintf(r->verdict, sizeof r->verdict, "%s",
                     varies ? "MATCH" : "NON-DISCRIMINATING");
            if (varies) r->ok = 1;
        }
    } else {
        /* The Python runner separates three ways a red gate is red for reasons that
         * are not the port; wc_fast reported all of them as MISMATCH:
         *   both sides constant     -> the fixture never varies the answer
         *   C constant, twin varies -> the port ignores its argument
         *   C varies, twin constant -> the twin never saw the input
         * Each sends you somewhere different, and none of them is "the port
         * disagrees", which is exactly what MISMATCH claims. */
        int c_varies = 0, py_varies = 0;
        for (int i = 1; i < nc; i++) {
            if (strcmp(c_cups[i], c_cups[0]) != 0) c_varies = 1;
            if (strcmp(py_cups[i], py_cups[0]) != 0) py_varies = 1;
        }
        const char *v = "MISMATCH";
        if (nc >= 2 && !c_varies && !py_varies) v = "NON-DISCRIMINATING";
        else if (nc >= 2 && !c_varies)          v = "PORT BLIND";
        else if (nc >= 2 && !py_varies)         v = "TWIN BLIND";
        /* Every input disagreed AND the live function returns a container: the two sides
         * are not even the same shape (Python's (scale, error) against a C int), so
         * reading the C body for a value bug starts in the wrong place. Label it. */
        if (g_structural[(int)(g - g_gate)] && r->mismatches == nc - refused)
            v = "RETURN SHAPE";
        r->ok = 0;
        snprintf(r->verdict, sizeof r->verdict, "%s", v);
    }
    r->elapsed = now_s() - t0;
}

static void run_chunk_harnesses(chunk_t *c) {
    for (int i = 0; i < c->count; i++) {
        int gi = c->start + i;
        compare_gate(&g_gate[gi], &g_result[gi]);
    }
}

/* Twin work is cut into SMALL chunks and pulled from a shared cursor: a chunk is
 * one Python process, so a wedged twin blocks only the handful of gates queued
 * behind it in that chunk, and the other pool threads keep moving. Chunking by
 * `workers` alone meant one hung gateway twin cost a whole 1/12 of the fleet. */
#define TWIN_CHUNK 8
static chunk_t g_task[MAX_GATES];
static int g_ntasks;
static volatile LONG g_cursor;

/* A chunk is killed at the deadline, so ONE slow twin costs the whole chunk its
 * answers and every gate in it reports TWIN TIMEOUT -- measured: eight gates whose
 * twins take 6-8s each (they import lsp/models/gateway-health) vanished from a
 * 60s-chunk run and answered fine when given their own process. Retry the gates a
 * killed chunk never answered, one per process, so a single slow twin gets the full
 * budget instead of starving its neighbours. */
static void retry_missing(chunk_t *c) {
    for (int i = 0; i < c->count; i++) {
        int gi = c->start + i;
        if (g_answer[gi][0] || g_gone[gi] || g_twin_error[gi]) continue;
        chunk_t one;
        one.idx = 100000 + c->idx * 16 + i;
        one.start = gi;
        one.count = 1;
        run_chunk_twins(&one);
        collect_answers(&one);
    }
}

static void twin_pool(void) {
    for (;;) {
#ifdef _WIN32
        LONG i = InterlockedIncrement(&g_cursor) - 1;
#else
        static long _c; long i = _c++;
#endif
        if (i >= g_ntasks) return;
        run_chunk_twins(&g_task[i]);
        collect_answers(&g_task[i]);
        retry_missing(&g_task[i]);
    }
}

#ifdef _WIN32
static DWORD WINAPI twins_thread(LPVOID p) { (void)p; twin_pool(); return 0; }
static DWORD WINAPI harness_thread(LPVOID p) { run_chunk_harnesses((chunk_t *)p); return 0; }
#endif

int main(int argc, char **argv) {
    const char *gates_file = NULL;
    const char *out_path = NULL;
    int workers = 8;
    bool informative = false;

    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--gates") && i + 1 < argc) gates_file = argv[++i];
        else if (!strcmp(argv[i], "--workers") && i + 1 < argc) workers = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) out_path = argv[++i];
        else if (!strcmp(argv[i], "--informative")) informative = true;
        else if (!strcmp(argv[i], "--trial-alts")) g_trial_alts = 1;
        else if (!strcmp(argv[i], "--timeout") && i + 1 < argc) {
            g_timeout_s = atoi(argv[++i]);
            /* The 60-second rule is a ceiling, not a default: a longer request is a
             * design defect, so cap it rather than honour it. */
            if (g_timeout_s > 60) { fprintf(stderr, "wc_fast: --timeout %d capped to 60s\n", g_timeout_s); g_timeout_s = 60; }
            if (g_timeout_s < 1) g_timeout_s = 1;
        }
        else if (!strcmp(argv[i], "--repo") && i + 1 < argc) snprintf(g_repo, sizeof g_repo, "%s", argv[++i]);
        else if (!strcmp(argv[i], "--python") && i + 1 < argc) g_python_arg = argv[++i];
    }
    if (!g_repo[0]) {
        const char *env = getenv("SLERMES_REPO");
        if (!env) die("pass --repo <slermes checkout>");
        snprintf(g_repo, sizeof g_repo, "%s", env);
    }
    {
        /* --python wins over the environment, and an EMPTY value is not a value. Measured: run
         * through tools/fast.sh the assignment never reached the child, WATERCUP_PYTHON arrived
         * set-but-empty, CreateProcess failed for every twin chunk, and every gate reported
         * TWIN TIMEOUT -- which reads as "the twin is slow", not "no interpreter was named". */
        const char *py = g_python_arg ? g_python_arg : getenv("WATERCUP_PYTHON");
        if (!py || !py[0]) die("pass --python <quarry venv python> (or set WATERCUP_PYTHON)");
        snprintf(g_python, sizeof g_python, "%s", py);
    }
#ifdef _WIN32
    /* The twin imports the quarry, whose Path.home() needs USERPROFILE/HOME. tools/fast.sh does
     * not always hand those to us (measured: every gate reported TWIN TIMEOUT while the twin was
     * actually raising "Could not determine home directory"). wc_run.py defaults the same three
     * variables; do it here too, deriving the home from the checkout's parent. */
    {
        char home[MAX_PATH_LEN];
        snprintf(home, sizeof home, "%s", g_repo);
        char *slash = strrchr(home, '/');
        if (!slash) slash = strrchr(home, 92);
        if (slash) *slash = 0;
        char buf[8];
        if (!GetEnvironmentVariableA("USERPROFILE", buf, sizeof buf))
            SetEnvironmentVariableA("USERPROFILE", home);
        if (!GetEnvironmentVariableA("HOME", buf, sizeof buf))
            SetEnvironmentVariableA("HOME", home);
        if (!GetEnvironmentVariableA("LOCALAPPDATA", buf, sizeof buf)) {
            char la[MAX_PATH_LEN];
            snprintf(la, sizeof la, "%s/AppData/Local", home);
            SetEnvironmentVariableA("LOCALAPPDATA", la);
        }
    }
#endif
    path_join(g_gates, sizeof g_gates, g_repo, "tests/watercup/gates");
    path_join(g_build, sizeof g_build, g_repo, "tests/watercup/build");
    path_join(g_twin_server, sizeof g_twin_server, g_repo, "tests/watercup/twin_server.py");
    if (!gates_file) die("--gates is required");

#ifdef _WIN32
    /* Hand every child the SAME sandbox home the twin server uses. Without this
     * the harness reads the operator's real home while the twin reads the
     * sandbox, and a gate whose fixture is "this file exists" diverges for a
     * reason that has nothing to do with the port (measured on the mcp_config
     * OAuth gate: 3 of 5 cups differed). */
    {
        char home[MAX_PATH_LEN];
        snprintf(home, sizeof home, "%s%chome_watercup", g_build, PATHSEP);
        SetEnvironmentVariableA("SLERMES_HOME", home);
        SetEnvironmentVariableA("HERMES_HOME", home);
        SetEnvironmentVariableA("WATERCUP_NO_BROWSER", "1");
    }
#endif

    static char names[MAX_GATES][160];
    int n = load_gate_list(gates_file, names, MAX_GATES);
    if (informative) {
        int k = 0;
        for (int i = 0; i < n; i++)
            if (is_informative(names[i])) memcpy(names[k++], names[i], 160);
        n = k;
    }
    if (n == 0) die("no gates selected");
    if (!g_gates[0] || !dir_exists(g_gates)) {
        fprintf(stderr, "wc_fast: gate dir not found: %s\n"
                        "  (a native exe cannot open an MSYS path like /c/Users/...;\n"
                        "   pass a C:/... path)\n", g_gates);
        return 2;
    }

    double t_all = now_s();
    int kept = 0;
    for (int i = 0; i < n; i++)
        if (load_gate(names[i], &g_gate[kept])) kept++;
    double t_load = now_s() - t_all;
    if (kept == 0) {
        /* Never report "0 gates in 0.00s" as if it were a result: an unreadable
         * gate.json and a gate that does not exist look identical downstream. */
        fprintf(stderr, "wc_fast: loaded 0 of %d gate(s) from %s -- first one: %s\n",
                n, gates_file, names[0]);
        return 2;
    }
    n = kept;

    int nchunks = workers < 1 ? 1 : workers;
    if (nchunks > n) nchunks = n;
    if (nchunks > MAX_CHUNKS) nchunks = MAX_CHUNKS;
    chunk_t chunks[MAX_CHUNKS];
    for (int c = 0; c < nchunks; c++) {
        chunks[c].idx = c;
        chunks[c].start = (int)((long long)c * n / nchunks);
        chunks[c].count = (int)((long long)(c + 1) * n / nchunks) - chunks[c].start;
    }

    double t1 = now_s();
    g_ntasks = 0;
    for (int start = 0; start < n; start += TWIN_CHUNK) {
        int count = n - start;
        if (count > TWIN_CHUNK) count = TWIN_CHUNK;
        g_task[g_ntasks].idx = g_ntasks;
        g_task[g_ntasks].start = start;
        g_task[g_ntasks].count = count;
        g_ntasks++;
    }
    g_cursor = 0;
#ifdef _WIN32
    {
        HANDLE th[MAX_CHUNKS];
        int nt = nchunks < g_ntasks ? nchunks : g_ntasks;
        for (int c = 0; c < nt; c++)
            th[c] = CreateThread(NULL, 0, twins_thread, NULL, 0, NULL);
        for (int c = 0; c < nt; c++)
            if (th[c]) { WaitForSingleObject(th[c], INFINITE); CloseHandle(th[c]); }
    }
#else
    twin_pool();
#endif
    for (int t = 0; t < g_ntasks; t++) collect_answers(&g_task[t]);
    double t_twins = now_s() - t1;

    double t2 = now_s();
#ifdef _WIN32
    HANDLE hth[MAX_CHUNKS];
    for (int c = 0; c < nchunks; c++)
        hth[c] = CreateThread(NULL, 0, harness_thread, &chunks[c], 0, NULL);
    for (int c = 0; c < nchunks; c++)
        if (hth[c]) { WaitForSingleObject(hth[c], INFINITE); CloseHandle(hth[c]); }
#else
    for (int c = 0; c < nchunks; c++) run_chunk_harnesses(&chunks[c]);
#endif
    double t_harness = now_s() - t2;

    int pass = 0, fail = 0;
    for (int i = 0; i < n; i++) { if (g_result[i].ok) pass++; else fail++; }

    double total = now_s() - t_all;
    printf("wc_fast: %d gates in %.2fs (%.1f gates/s, %d chunks)\n",
           n, total, n / (total > 0 ? total : 1), nchunks);
    printf("  load %.2fs | twins %.2fs | harnesses %.2fs\n", t_load, t_twins, t_harness);
    printf("  MATCH %d  FAILING %d\n", pass, fail);

    if (out_path) {
        FILE *of = fopen(out_path, "a");
        if (of) {
            for (int i = 0; i < n; i++) {
                fprintf(of, "{\"gate\": \"%s\", \"ok\": %s, \"mismatches\": %d, "
                            "\"classification\": \"%s\", \"verdict\": \"%s\", "
                            "\"elapsed\": %.3f}\n",
                        g_gate[i].name, g_result[i].ok ? "true" : "false",
                        g_result[i].mismatches, g_gate[i].cls,
                        g_result[i].verdict, g_result[i].elapsed);
            }
            fclose(of);
        }
    }
    return fail == 0 ? 0 : 1;
}
