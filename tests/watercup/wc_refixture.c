/* wc_refixture — find inputs that make a gate's answer move, in C.
 *
 * A gate whose five inputs all yield one cup proves nothing: it agrees whatever the
 * port does. The Python version of this tool asked the TWIN, which meant importing
 * the quarry module once per probe -- minutes per gate, an hour for the fleet.
 *
 * The harness is C and costs ~50 ms, so ask it instead: try contrasting input sets,
 * keep the first one whose cups vary, and write it beside the gate as
 * inputs_alt.json. wc_fast prefers that file when it is present, so the gate can be
 * judged immediately and the gate.json stays untouched until someone accepts it.
 *
 * Usage: wc_refixture --repo DIR --gates LIST [--out JSONL] [--limit N]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <windows.h>
#include "libjson/json.h"

#define MAX_IN  6
#define MAX_LINE 8192
/* A generated harness reads five argv slots per call (it indexes argv[i] against
 * argv[2+(i+1)%5]), so five values is the natural chunk: one process, five calls. */
#define BATCH 5

static const char *POOL[] = {
    "0", "1", "-1", "", "a", "SKILL.md", "/tmp", "0.0", "1.5",
    "True", "False", "null", "[]", "{}", "default", "community",
    "builtin", "3.14159", "1024.0", "-2.5", "2024-01-01T00:00:00Z",
    "x/y.z", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
};
#define NPOOL ((int)(sizeof POOL / sizeof POOL[0]))

/* Windows argument quoting: a fixture carrying quotes of its own must survive the
 * command-line parser, or one argument arrives as several (measured: 8 -> 13). */
/* _popen goes through cmd.exe, which does not understand the MSVCRT backslash
 * escaping -- it needs an inner quote doubled instead. Measured: the backslash form
 * made cmd report "The filename, directory name, or volume label syntax is
 * incorrect" and every gate looked CONSTANT. */
static void quote_cmd(const char *s, char *dst, size_t cap) {
    size_t o = 0;
    if (o + 1 < cap) dst[o++] = '"';
    for (const char *q = s; *q && o + 3 < cap; q++) {
        if (*q == '"') { dst[o++] = '"'; dst[o++] = '"'; }
        else dst[o++] = *q;
    }
    if (o + 2 < cap) dst[o++] = '"';
    dst[o] = '\0';
}

static void quote_win(const char *s, char *dst, size_t cap) {
    size_t o = 0;
    if (o + 1 < cap) dst[o++] = '"';
    for (const char *q = s; *q && o + 4 < cap; q++) {
        int bs = 0;
        while (*q == '\\') { bs++; q++; if (!*q) break; }
        if (!*q) { while (bs-- > 0 && o + 4 < cap) dst[o++] = '\\'; break; }
        if (*q == '"') {
            for (int k = 0; k <= bs && o + 4 < cap; k++) dst[o++] = '\\';
            if (o + 3 < cap) dst[o++] = '"';
        } else {
            for (int k = 0; k < bs && o + 4 < cap; k++) dst[o++] = '\\';
            dst[o++] = *q;
        }
    }
    if (o + 2 < cap) { dst[o++] = '"'; }
    dst[o] = '\0';
}

/* CreateProcess, not _popen. Three separate cmd.exe quoting rules (inner quotes
 * doubled, no forward slashes, an extra wrapping pair) each silently truncated the
 * command line: the harness printed "usage:" with the correct label, meaning argc
 * came up short and not one candidate was ever actually measured. wc_fast has spawned
 * these same harnesses correctly for thousands of gates with the code below. */
static int run_harness(const char *exe, const char *label, char *const argv[], int n,
                       char *out, size_t cap) {
    char *args[64];
    int k = 0;
    args[k++] = (char *)exe;
    args[k++] = (char *)label;
    for (int i = 0; i < n && k < 63; i++) args[k++] = argv[i];
    args[k] = NULL;

    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE rd = NULL, wr = NULL;
    if (!CreatePipe(&rd, &wr, &sa, 0)) return -1;
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    static char cmdline[65536];
    size_t off = 0;
    cmdline[0] = '\0';
    for (int i = 0; args[i] && off + 2 < sizeof cmdline; i++) {
        cmdline[off++] = '"';
        for (const char *q = args[i]; *q && off + 3 < sizeof cmdline; q++) {
            int bs = 0;
            while (*q == '\\') { bs++; q++; if (!*q) break; }
            if (!*q) { while (bs-- > 0 && off + 3 < sizeof cmdline) cmdline[off++] = '\\'; break; }
            if (*q == '"') {
                for (int b = 0; b <= bs && off + 3 < sizeof cmdline; b++) cmdline[off++] = '\\';
                if (off + 2 < sizeof cmdline) cmdline[off++] = '"';
            } else {
                for (int b = 0; b < bs && off + 3 < sizeof cmdline; b++) cmdline[off++] = '\\';
                cmdline[off++] = *q;
            }
        }
        if (off + 2 < sizeof cmdline) { cmdline[off++] = '"'; cmdline[off++] = ' '; }
        cmdline[off] = '\0';
    }

    STARTUPINFOA si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si); memset(&pi, 0, sizeof pi);
    si.cb = sizeof si;
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = wr; si.hStdError = wr; si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    if (!CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(rd); CloseHandle(wr);
        return -1;
    }
    CloseHandle(wr);
    size_t used = 0; DWORD got = 0;
    while (used + 1 < cap &&
           ReadFile(rd, out + used, (DWORD)(cap - 1 - used), &got, NULL) && got > 0) used += got;
    out[used] = '\0';
    bool to = (WaitForSingleObject(pi.hProcess, 20000) == WAIT_TIMEOUT);
    if (to) { TerminateProcess(pi.hProcess, 124); WaitForSingleObject(pi.hProcess, 3000); }
    DWORD rc = 0;
    GetExitCodeProcess(pi.hProcess, &rc);
    CloseHandle(pi.hProcess); CloseHandle(pi.hThread); CloseHandle(rd);
    return to ? -2 : (int)rc;
}

/* The cup rule has to be wc_fast's rule exactly, or the two tools disagree about the
 * same gate. wc_fast takes the first run of exactly 16 hex digits in a line and
 * ignores the line otherwise -- which is why a harness that prints a label line
 * ("lsp server list") and then its cup is read correctly there and was misread here:
 * counting every line made two identical answers look like a varying one. */
typedef struct { HANDLE rd, proc; } probe_t;

static void make_cmd(char *cmdline, size_t cap, const char *exe, const char *label,
                     char *const argv[], int n) {
    /* The old array stopped at 61 arguments; a paired-window sweep hands the harness
     * 120 (five partners against 23 primaries, five times over), and the overflow was
     * silent -- the child simply saw a shorter argv and the cup count disagreed. */
    char *args[5 + 5 * NPOOL + 4]; int k = 0;
    args[k++] = (char *)exe; args[k++] = (char *)label;
    for (int i = 0; i < n && k < 5 + 5 * NPOOL + 3; i++) args[k++] = argv[i];
    args[k] = NULL;
    size_t off = 0; cmdline[0] = '\0';
    for (int i = 0; args[i] && off + 2 < cap; i++) {
        cmdline[off++] = '"';
        for (const char *q = args[i]; *q && off + 4 < cap; q++) {
            int bs = 0;
            while (*q == '\\') { bs++; q++; if (!*q) break; }
            if (!*q) { while (bs-- > 0 && off + 4 < cap) cmdline[off++] = '\\'; break; }
            if (*q == '"') {
                for (int b = 0; b <= bs && off + 4 < cap; b++) cmdline[off++] = '\\';
                if (off + 3 < cap) cmdline[off++] = '"';
            } else {
                for (int b = 0; b < bs && off + 4 < cap; b++) cmdline[off++] = '\\';
                cmdline[off++] = *q;
            }
        }
        if (off + 3 < cap) { cmdline[off++] = '"'; cmdline[off++] = ' '; }
        cmdline[off] = '\0';
    }
}

/* Probes are independent, so they run at once: a gate that never varies is the worst
 * case (every candidate), and doing that serially put 197 gates at nine minutes.
 * Launched together, a gate costs one process lifetime instead of forty-six. */
static int spawn_probe(const char *exe, const char *label, char *const argv[], int n,
                       probe_t *pr, char *cmdline, size_t cap) {
    SECURITY_ATTRIBUTES sa = {sizeof sa, NULL, TRUE};
    HANDLE wr = NULL;
    if (!CreatePipe(&pr->rd, &wr, &sa, 0)) return -1;
    SetHandleInformation(pr->rd, HANDLE_FLAG_INHERIT, 0);
    make_cmd(cmdline, cap, exe, label, argv, n);
    STARTUPINFOA si; PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof si); memset(&pi, 0, sizeof pi);
    si.cb = sizeof si; si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdOutput = wr; si.hStdError = wr; si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    BOOL ok = CreateProcessA(NULL, cmdline, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);
    CloseHandle(wr);
    if (!ok) { CloseHandle(pr->rd); pr->proc = NULL; return -1; }
    pr->proc = pi.hProcess;
    CloseHandle(pi.hThread);
    return 0;
}

/* A harness that blocks forever must not block the tool: one gate in the fleet does a
 * network call, and an unbounded ReadFile turned a 3-minute sweep into a dead process
 * with 84 of 356 verdicts written. Read with a deadline, then kill. */
#define PROBE_TIMEOUT_MS 20000

/* returns 0 = child exited and pipe drained, 1 = pipe closed, 2 = deadline hit */
static int wait_read(probe_t *pr, char *out, size_t cap, size_t *used, DWORD deadline) {
    for (;;) {
        DWORD avail = 0;
        if (!PeekNamedPipe(pr->rd, NULL, 0, NULL, &avail, NULL)) return 1;
        if (avail) {
            char discard[4096];
            DWORD got = 0;
            size_t space = cap - 1 - *used;
            if (space) {
                DWORD want = (DWORD)(avail < space ? avail : space);
                if (!ReadFile(pr->rd, out + *used, want, &got, NULL) || got == 0) return 1;
                *used += got;
            } else {
                DWORD want = avail < sizeof discard ? avail : (DWORD)sizeof discard;
                if (!ReadFile(pr->rd, discard, want, &got, NULL) || got == 0) return 1;
            }
            continue;
        }
        if (WaitForSingleObject(pr->proc, 25) == WAIT_OBJECT_0) {
            if (!PeekNamedPipe(pr->rd, NULL, 0, NULL, &avail, NULL) || avail == 0) return 0;
            continue;
        }
        if (GetTickCount() > deadline) return 2;
    }
}

static void reap_probe(probe_t *pr, char *out, size_t cap, int *rc) {
    size_t used = 0;
    int why = 0;
    out[0] = '\0';
    if (pr->rd) why = wait_read(pr, out, cap, &used, GetTickCount() + PROBE_TIMEOUT_MS);
    out[used] = '\0';
    if (pr->proc) {
        DWORD code = 0;
        if (why == 2) { TerminateProcess(pr->proc, 124); WaitForSingleObject(pr->proc, 3000); }
        else WaitForSingleObject(pr->proc, 5000);
        GetExitCodeProcess(pr->proc, &code);
        CloseHandle(pr->proc);
        *rc = why == 2 ? -2 : (int)code;
    } else *rc = -1;
    if (pr->rd) CloseHandle(pr->rd);
    pr->rd = NULL; pr->proc = NULL;
}

static int cups_of(const char *out, char cups[][160], int cap) {
    int n = 0;
    const char *p = out;
    while (*p && n < cap) {
        const char *e = p;
        while (*e && *e != '\n') e++;
        const char *h = p;
        while (h < e && !isxdigit((unsigned char)*h)) h++;
        int run = 0;
        while (h + run < e && isxdigit((unsigned char)h[run])) run++;
        if (run == 16 && h + run <= e) {
            memcpy(cups[n], h, 16);
            cups[n][16] = '\0';
            n++;
        }
        if (!*e) break;
        p = e + 1;
    }
    return n;
}

static int distinct(const char cups[][160], int n) {
    int d = 0;
    for (int i = 0; i < n; i++) {
        int seen = 0;
        for (int j = 0; j < i; j++) if (strcmp(cups[i], cups[j]) == 0) { seen = 1; break; }
        if (!seen) d++;
    }
    return d;
}

/* ---- verdict cache ------------------------------------------------------
 * The probe pool is a fixed table and the cup rule is wc_fast's fixed rule, so a
 * gate that came back CONSTANT stays CONSTANT until its own harness, its
 * gate.json inputs, or the linked fixture binary changes. Re-proving that costs
 * 46 process spawns (~1.8 s here), and that -- not the classification -- is what
 * made a fleet pass take minutes. The key below is a hash over exactly those
 * three files plus CACHE_VERSION, so any edit that could change the answer
 * invalidates the entry.
 *
 * A budget-capped run never writes a verdict: "I stopped looking" is not
 * "constant", and a cache full of budgets pretending to be proofs is how a
 * measurement becomes a ritual. Those gates are reported UNPROVEN. */
#define CACHE_VERSION 3

typedef struct { char gate[200]; unsigned long long sig; int outcome; int cups; } centry_t;
static centry_t *CACHE;
static int NCACHE, CCAP;
enum { C_CONST = 0, C_REFIX = 1, C_VARIES = 2 };

static const char *cache_outcome_name(int o) {
    return o == C_REFIX ? "REFIXTURED" : o == C_VARIES ? "ALREADY_VARIES" : "CONSTANT";
}

static unsigned long long fnv1a(unsigned long long h, const char *p, size_t n) {
    for (size_t i = 0; i < n; i++) { h ^= (unsigned char)p[i]; h *= 1099511628211ULL; }
    return h;
}

static void fold_stamp(unsigned long long *h, const char *path) {
    WIN32_FILE_ATTRIBUTE_DATA fa;
    char tmp[128];
    int n;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &fa))
        n = snprintf(tmp, sizeof tmp, "|missing");
    else
        n = snprintf(tmp, sizeof tmp, "|%llu:%llu",
                     (unsigned long long)(((unsigned long long)fa.nFileSizeHigh << 32) | fa.nFileSizeLow),
                     (unsigned long long)(((unsigned long long)fa.ftLastWriteTime.dwHighDateTime << 32) |
                                          fa.ftLastWriteTime.dwLowDateTime));
    if (n > 0) *h = fnv1a(*h, tmp, (size_t)n);
}

static unsigned long long gate_sig(const char *gj, const char *hc, const char *exe, int copies) {
    char head[32];
    unsigned long long h = 1469598103934665603ULL;
    int n = snprintf(head, sizeof head, "v%d-c%d", CACHE_VERSION, copies);
    if (n > 0) h = fnv1a(h, head, (size_t)n);
    fold_stamp(&h, hc);
    fold_stamp(&h, gj);
    fold_stamp(&h, exe);
    return h;
}

static int file_exists(const char *p) {
    DWORD a = GetFileAttributesA(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static centry_t *cache_find(const char *gate) {
    for (int i = 0; i < NCACHE; i++) if (!strcmp(CACHE[i].gate, gate)) return &CACHE[i];
    return NULL;
}

static void cache_set(const char *gate, unsigned long long sig, int outcome, int cups) {
    centry_t *e = cache_find(gate);
    if (!e) {
        if (NCACHE == CCAP) {
            int nc = CCAP ? CCAP * 2 : 256;
            centry_t *grown = realloc(CACHE, (size_t)nc * sizeof *CACHE);
            if (!grown) return;
            CACHE = grown; CCAP = nc;
        }
        e = &CACHE[NCACHE++];
        snprintf(e->gate, sizeof e->gate, "%s", gate);
    }
    e->sig = sig; e->outcome = outcome; e->cups = cups;
}

static void cache_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return;
    static char lb[2048];
    while (fgets(lb, sizeof lb, f)) {
        json_t *r = json_parse(lb, NULL);
        if (!r) continue;
        const char *g = json_get_str(r, "gate", "");
        const char *s = json_get_str(r, "sig", "");
        const char *o = json_get_str(r, "outcome", "");
        if (g[0] && s[0])
            cache_set(g, strtoull(s, NULL, 16),
                      !strcmp(o, "REFIXTURED") ? C_REFIX : !strcmp(o, "ALREADY_VARIES") ? C_VARIES : C_CONST,
                      (int)json_get_num(r, "cups", 0));
        json_free(r);
    }
    fclose(f);
}

static void cache_put(const char *path, const char *gate, unsigned long long sig,
                      int outcome, int cups) {
    cache_set(gate, sig, outcome, cups);
    FILE *f = fopen(path, "ab");
    if (!f) return;
    fprintf(f, "{\"gate\":\"%s\",\"sig\":\"%016llx\",\"outcome\":\"%s\",\"cups\":%d}\n",
            gate, sig, cache_outcome_name(outcome), cups);
    fclose(f);
}

int main(int argc, char **argv) {
    const char *repo = NULL, *list = NULL, *outpath = NULL;
    int limit = 1000;
    /* budget: how many candidate probes one gate may cost. The full pool is
     * 2*NPOOL; a gate that varies usually does so in the first wave, so a small
     * budget costs nothing on the wins and only truncates the ones that were
     * going to be CONSTANT anyway -- and those are the ones the cache remembers. */
    int budget = 2 * NPOOL, wave = 6;
    /* copies: how many times each primary appears per window. Position in the launch
     * decides which partner a call gets (partner = args[(k+1)%5]), so a primary seen
     * once per window meets only one partner per window -- five partners out of 23.
     * Three copies met everything the old 46-launch mode met on the sample, at a
     * fraction of the calls; --copies 5 gives every primary every partner. */
    int copies = 3;
    int force = 0, use_cache = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) repo = argv[++i];
        else if (!strcmp(argv[i], "--gates") && i + 1 < argc) list = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) outpath = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) limit = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--budget") && i + 1 < argc) budget = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--wave") && i + 1 < argc) wave = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--copies") && i + 1 < argc) copies = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--force")) force = 1;
        else if (!strcmp(argv[i], "--no-cache")) use_cache = 0;
    }
    if (budget < 1) budget = 1;
    if (budget > 2 * NPOOL) budget = 2 * NPOOL;
    if (wave < 1) wave = 1;
    if (wave > budget) wave = budget;
    if (copies < 1) copies = 1;
    if (copies > 5) copies = 5;
    if (!repo || !list) { fprintf(stderr, "usage: wc_refixture --repo DIR --gates LIST\n"); return 2; }

    FILE *lf = fopen(list, "rb");
    if (!lf) { fprintf(stderr, "no list: %s\n", list); return 2; }
    FILE *out = outpath ? fopen(outpath, "wb") : stdout;
    if (!out) { fprintf(stderr, "cannot write %s\n", outpath ? outpath : "(stdout)"); return 2; }

    char cachepath[1200];
    snprintf(cachepath, sizeof cachepath, "%s/tests/watercup/build/wc_refixture_cache.jsonl", repo);
    if (use_cache) cache_load(cachepath);

    ULONGLONG t0 = GetTickCount64();
    char line[512];
    int done = 0, improved = 0, constant = 0, kept = 0, cached = 0, unproven = 0, legacy_fb = 0;
    static char buf[MAX_LINE * 4];
    while (fgets(line, sizeof line, lf) && done < limit) {
        char *nl = strpbrk(line, "\r\n"); if (nl) *nl = '\0';
        if (!line[0]) continue;
        done++;

        char gate_dir[1024], gj[1100], hc[1200], exe[1200], alt[1200];
        snprintf(gate_dir, sizeof gate_dir, "%s/tests/watercup/gates/%s", repo, line);
        snprintf(gj, sizeof gj, "%s/gate.json", gate_dir);
        snprintf(alt, sizeof alt, "%s/inputs_alt.json", gate_dir);
        snprintf(hc, sizeof hc, "%s/harness.c", gate_dir);
        snprintf(exe, sizeof exe, "%s/tests/watercup/build/%s.exe", repo, line);

        unsigned long long sig = gate_sig(gj, hc, exe, copies);
        if (use_cache && !force) {
            centry_t *c = cache_find(line);
            /* A cached REFIXTURED claim only survives while the file it produced is
             * still there; otherwise this would report a fixture that does not exist. */
            if (c && c->sig == sig && (c->outcome == C_CONST || file_exists(alt))) {
                cached++;
                if (c->outcome == C_CONST) {
                    constant++;
                    fprintf(stderr, "  %d CONSTANT(cached) %s\n", done, line);
                    fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"CONSTANT\",\"cached\":true}\n", line);
                } else if (c->outcome == C_VARIES) {
                    kept++;
                    fprintf(stderr, "  %d ALREADY_VARIES(cached) %s (%d cups)\n", done, line, c->cups);
                    fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"ALREADY_VARIES\",\"cups\":%d,\"cached\":true}\n",
                            line, c->cups);
                } else {
                    improved++;
                    fprintf(stderr, "  %d REFIXTURED(cached) %s (%d cups)\n", done, line, c->cups);
                    fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"REFIXTURED\",\"cups\":%d,\"cached\":true}\n",
                            line, c->cups);
                }
                fflush(out);
                continue;
            }
        }

        FILE *f = fopen(gj, "rb");
        if (!f) continue;
        size_t n = fread(buf, 1, sizeof buf - 1, f);
        buf[n] = '\0';
        fclose(f);
        json_t *root = json_parse(buf, NULL);
        if (!root) continue;
        json_t *ins = json_obj_get(root, "inputs");
        /* gate.json spells it c_fn. Reading the wrong key handed the harness its
         * py_fn instead, the harness printed "usage:" and exited 2, and all 39 gates
         * came back CONSTANT -- a tool reporting a dead fixture when it had simply
         * failed to call the harness. */
        const char *label = json_get_str(root, "c_fn", "");
        if (label[0] == '\0') label = json_get_str(root, "c_name", "");
        if (label[0] == '\0') label = json_get_str(root, "py_fn", "gate");

        char base[MAX_IN][1024]; int nb = 0;
        if (ins && ins->type == JSON_ARRAY)
            for (int i = 0; i < (int)json_len(ins) && nb < MAX_IN; i++) {
                json_t *e = json_get(ins, (size_t)i);
                const char *s = (e && e->type == JSON_STRING && e->str_val) ? e->str_val : "";
                snprintf(base[nb], sizeof base[nb], "%s", s);
                nb++;
            }

        char cups[MAX_IN][160];
        char *argp[MAX_IN];
        /* No zero-argument probe here: it made the harness print usage and exit 2,
         * and that exit code then gated the real base probe out of existence, so no
         * gate was ever measured against its own inputs. */
        int rc = 0;
        int best = -1, bestn = 0, bestd = 0;
        int probed = 0;   /* candidate probes actually spent on this gate */
        int swept = 0;    /* the entire candidate space was measured, not truncated */
        int timed_out = 0; /* the harness blocked past the probe deadline */
        char chosen[MAX_IN][1024];

        /* base first */
        for (int i = 0; i < nb; i++) argp[i] = base[i];
        if (getenv("WCREF_DEBUG"))
            fprintf(stderr, "  BASE rc=%d nb=%d out=%.120s\n", rc, nb, buf);
        if (nb >= 2 && rc == 0) {
            if (run_harness(exe, label, argp, nb, buf, sizeof buf) == 0) {
                int nc = cups_of(buf, cups, MAX_IN);
                int d = distinct(cups, nc);
                if (d > 1) { best = 0; bestn = nb; bestd = d;
                             for (int i = 0; i < nb; i++) snprintf(chosen[i], sizeof chosen[i], "%s", base[i]); }
            }
        }
        if (best < 0) {
            /* ONE PROCESS, MANY PAIRS. A generated harness loops over argv and makes one
             * call per argument, pairing argv[i] against argv[2 + (i-2+1)%5]. That mod-5
             * window means the FIRST FIVE arguments are the pool of "other" operands and
             * every later argument is a primary, so 28 arguments are 28 calls -- 5
             * partners against 23 primaries -- for the price of ONE process. The old mode
             * paid one process per candidate, and that price is startup (a 47 MB
             * statically linked fixture image mapped per launch, ~54 ms), not the
             * function; 46 candidates meant 46 startups per gate.
             *
             * Five windows rotate the partner set so every value is tried as both primary
             * and partner. A cup that differs anywhere proves the gate can be judged, and
             * the fixture is then BUILT from the two differing pairs and MEASURED -- a
             * fixture claim inferred from some other run is a guess until it runs. */
            static probe_t bp;
            static char bcmd[65536];
            static char wargs[5 + 5 * NPOOL][1024];
            static char *wargv[5 + 5 * NPOOL];
            static char bbuf[1 << 20];
            static char wcups[256][160];
            int shape_ok = 1, nwin = (NPOOL + 4) / 5, done_win = 0;
            int last_ncc = -2, last_m = 0;
            for (int w = 0; w < nwin && best < 0; w++) {
                if (probed >= budget) break;
                /* partners first (they are the mod-5 window), then each primary once per
                 * copy. The copies exist to give one primary several partners inside a
                 * single launch; the rotating window already provides that across
                 * windows, and every copy is another 23 REAL function calls -- for a
                 * gate whose function opens sqlite or shells out to git that is the
                 * dominant cost, so default to one copy. */
                int m = 0;
                for (int k = 0; k < 5; k++) snprintf(wargs[m++], 1024, "%s", POOL[(w * 5 + k) % NPOOL]);
                for (int p = 0; p < copies; p++)
                    for (int k = 0; k < NPOOL; k++) snprintf(wargs[m++], 1024, "%s", POOL[k]);
                for (int i = 0; i < m; i++) wargv[i] = wargs[i];
                last_m = m;
                if (spawn_probe(exe, label, wargv, m, &bp, bcmd, sizeof bcmd) != 0) { shape_ok = 0; break; }
                int prc = -1;
                probed++;
                reap_probe(&bp, bbuf, sizeof bbuf, &prc);
                if (prc == -2) { timed_out = 1; shape_ok = 0; break; }
                int ncc = prc == 0 ? cups_of(bbuf, wcups, 256) : -1;
                last_ncc = ncc;
                if (ncc != m) { shape_ok = 0; break; }   /* not one call per argument */
                done_win++;
                int xi = -1;
                for (int j = 1; j < ncc; j++) if (strcmp(wcups[j], wcups[0])) { xi = j; break; }
                if (xi < 0) continue;
                /* call j ran primary wargs[j] against partner wargs[(j+1)%5]; the two
                 * differing calls become a five-argument fixture that carries both. */
                char mix[5][1024];
                char *margv[5];
                snprintf(mix[0], 1024, "%s", wargs[0]);
                snprintf(mix[1], 1024, "%s", wargs[1]);
                snprintf(mix[2], 1024, "%s", wargs[xi]);
                snprintf(mix[3], 1024, "%s", wargs[(xi + 1) % 5]);
                snprintf(mix[4], 1024, "%s", POOL[0]);
                for (int i = 0; i < 5; i++) margv[i] = mix[i];
                if (probed < budget && run_harness(exe, label, margv, 5, bbuf, sizeof bbuf) == 0) {
                    probed++;
                    int mc = cups_of(bbuf, wcups, 64);
                    if (distinct(wcups, mc) > 1) {
                        best = 1; bestn = 5; bestd = distinct(wcups, mc);
                        for (int i = 0; i < 5; i++) snprintf(chosen[i], sizeof chosen[i], "%s", mix[i]);
                    }
                }
            }
            if (best < 0 && shape_ok && done_win == nwin) swept = 1;
            if (getenv("WCREF_DEBUG"))
                fprintf(stderr, "  PROBE gate=%s wins=%d/%d probed=%d shape_ok=%d best=%d ncc=%d m=%d\n",
                        line, done_win, nwin, probed, shape_ok, best, last_ncc, last_m);

            if (best < 0 && !shape_ok && !timed_out) {
                /* This harness does not emit one cup per argument (it reads a fixed
                 * argv slot, or exits early). Fall back to one process per candidate,
                 * five copies of one value -- correct, just four times the startups. */
                static probe_t pr[2 * NPOOL];
                static char cand[2 * NPOOL][5][1024];
                static char *cargv[2 * NPOOL][5];
                static char linebuf[2 * NPOOL][65536];
                int ncand = 0;
                for (int a = 0; a < NPOOL; a++, ncand++)
                    for (int i = 0; i < 5; i++) {
                        snprintf(cand[ncand][i], 1024, "%s", POOL[a]);
                        cargv[ncand][i] = cand[ncand][i];
                    }
                for (int a = 0; a < NPOOL; a++, ncand++) {
                    int b = NPOOL - 1 - a;
                    snprintf(cand[ncand][0], 1024, "%s", POOL[a]);
                    snprintf(cand[ncand][1], 1024, "%s", POOL[b]);
                    snprintf(cand[ncand][2], 1024, "%s", POOL[a]);
                    snprintf(cand[ncand][3], 1024, "%s", POOL[b]);
                    snprintf(cand[ncand][4], 1024, "%s", POOL[a]);
                    for (int i = 0; i < 5; i++) cargv[ncand][i] = cand[ncand][i];
                }
                int stop = ncand < budget ? ncand : budget;
                int ran = 0;
                legacy_fb++;
                for (int c0 = 0; c0 < stop && best < 0; c0 += wave) {
                    int hi = c0 + wave;
                    if (hi > stop) hi = stop;
                    for (int c = c0; c < hi; c++)
                        spawn_probe(exe, label, cargv[c], 5, &pr[c], linebuf[c], sizeof linebuf[c]);
                    for (int c = c0; c < hi; c++) {
                        int prc = -1;
                        reap_probe(&pr[c], linebuf[c], sizeof linebuf[c], &prc);
                        probed++; ran++;
                        if (best >= 0 || prc != 0) continue;
                        int ncc = cups_of(linebuf[c], cups, MAX_IN);
                        int d = distinct(cups, ncc);
                        if (d > 1) {
                            best = 1; bestn = 5; bestd = d;
                            for (int i = 0; i < 5; i++) snprintf(chosen[i], sizeof chosen[i], "%s", cargv[c][i]);
                        }
                    }
                }
                swept = (ran >= ncand);
            }
        }
        json_free(root);

        if (best < 0) {
            if (timed_out) {
                /* The harness blocked past the deadline and was killed. That is a fact
                 * about the gate, not about the fixture: report it as itself. */
                unproven++;
                fprintf(stderr, "  %d HARNESS TIMEOUT %s\n", done, line);
                fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"HARNESS_TIMEOUT\"}\n", line);
            } else if (swept) {
                /* The whole pool was measured: this gate answers the same thing
                 * whatever it is handed, and that is now a fact worth remembering
                 * (the cache key covers the harness, the inputs and the fixture). */
                constant++;
                fprintf(stderr, "  %d CONSTANT %s\n", done, line);
                fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"CONSTANT\"}\n", line);
                if (use_cache) cache_put(cachepath, line, sig, C_CONST, 0);
            } else {
                /* The budget stopped the search. Not the same claim, so not the
                 * same word: a capped gate is unproven, never constant. */
                unproven++;
                fprintf(stderr, "  %d UNPROVEN %s (%d/%d probes)\n", done, line, probed, budget);
                fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"UNPROVEN\",\"probes\":%d}\n", line, probed);
            }
        } else if (best == 0) {
            kept++;
            fprintf(stderr, "  %d ALREADY_VARIES %s\n", done, line);
            fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"ALREADY_VARIES\",\"cups\":%d}\n", line, bestd);
            if (use_cache) cache_put(cachepath, line, sig, C_VARIES, bestd);
        } else {
            improved++;
            fprintf(stderr, "  %d REFIXTURED %s (%d cups)\n", done, line, bestd);
            fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"REFIXTURED\",\"cups\":%d}\n", line, bestd);
            FILE *af = fopen(alt, "wb");
            if (af) {
                fprintf(af, "[\n");
                for (int i = 0; i < bestn; i++)
                    fprintf(af, "  \"%s\"%s\n", chosen[i], i + 1 < bestn ? "," : "");
                fprintf(af, "]\n");
                fclose(af);
                if (use_cache) cache_put(cachepath, line, sig, C_REFIX, bestd);
            }
        }
        fflush(out);
    }
    fprintf(stderr, "wc_refixture: %d gates in %.2fs | refixtured %d | already varies %d | constant %d"
                    " | unproven %d | cached %d | legacy %d\n",
            done, (double)(GetTickCount64() - t0) / 1000.0,
            improved, kept, constant, unproven, cached, legacy_fb);
    return 0;
}
