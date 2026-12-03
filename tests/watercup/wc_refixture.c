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
    char *args[64]; int k = 0;
    args[k++] = (char *)exe; args[k++] = (char *)label;
    for (int i = 0; i < n && k < 63; i++) args[k++] = argv[i];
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

static void reap_probe(probe_t *pr, char *out, size_t cap, int *rc) {
    size_t used = 0; DWORD got = 0;
    while (pr->proc && used + 1 < cap &&
           ReadFile(pr->rd, out + used, (DWORD)(cap - 1 - used), &got, NULL) && got > 0) used += got;
    out[used] = '\0';
    if (pr->proc) {
        DWORD code = 0;
        WaitForSingleObject(pr->proc, 20000);
        GetExitCodeProcess(pr->proc, &code);
        CloseHandle(pr->proc);
        *rc = (int)code;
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

int main(int argc, char **argv) {
    const char *repo = NULL, *list = NULL, *outpath = NULL;
    int limit = 1000;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--repo") && i + 1 < argc) repo = argv[++i];
        else if (!strcmp(argv[i], "--gates") && i + 1 < argc) list = argv[++i];
        else if (!strcmp(argv[i], "--out") && i + 1 < argc) outpath = argv[++i];
        else if (!strcmp(argv[i], "--limit") && i + 1 < argc) limit = atoi(argv[++i]);
    }
    if (!repo || !list) { fprintf(stderr, "usage: wc_refixture --repo DIR --gates LIST\n"); return 2; }

    FILE *lf = fopen(list, "rb");
    if (!lf) { fprintf(stderr, "no list: %s\n", list); return 2; }
    FILE *out = outpath ? fopen(outpath, "wb") : stdout;
    if (!out) { fprintf(stderr, "cannot write %s\n", outpath ? outpath : "(stdout)"); return 2; }

    char line[512];
    int done = 0, improved = 0, constant = 0, kept = 0;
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
            /* singletons, then mirrored pairs -- launched together, reaped in order */
            static probe_t pr[2 * NPOOL];
            static char cand[2 * NPOOL][5][1024];
            static char *cargv[2 * NPOOL][5];
            static char linebuf[2 * NPOOL][65536];
            int ncand = 0;
            for (int a = 0; a < NPOOL; a++, ncand++) {
                for (int i = 0; i < 5; i++) {
                    snprintf(cand[ncand][i], 1024, "%s", POOL[a]);
                    cargv[ncand][i] = cand[ncand][i];
                }
            }
            for (int a = 0; a < NPOOL; a++, ncand++) {
                int b = NPOOL - 1 - a;
                cargv[ncand][0] = cand[ncand][0]; snprintf(cand[ncand][0], 1024, "%s", POOL[a]);
                snprintf(cand[ncand][1], 1024, "%s", POOL[b]);
                snprintf(cand[ncand][2], 1024, "%s", POOL[a]);
                snprintf(cand[ncand][3], 1024, "%s", POOL[b]);
                snprintf(cand[ncand][4], 1024, "%s", POOL[a]);
                for (int i = 0; i < 5; i++) cargv[ncand][i] = cand[ncand][i];
            }
            for (int c = 0; c < ncand; c++) spawn_probe(exe, label, cargv[c], 5, &pr[c], linebuf[c], sizeof linebuf[c]);
            for (int c = 0; c < ncand; c++) {
                int prc = -1;
                reap_probe(&pr[c], linebuf[c], sizeof linebuf[c], &prc);
                if (best >= 0 || prc != 0) continue;
                int ncc = cups_of(linebuf[c], cups, MAX_IN);
                int d = distinct(cups, ncc);
                if (d > 1) {
                    best = 1; bestn = 5; bestd = d;
                    for (int i = 0; i < 5; i++) snprintf(chosen[i], sizeof chosen[i], "%s", cargv[c][i]);
                    for (int k = c + 1; k < ncand; k++) {
                        int junk = 0;
                        reap_probe(&pr[k], linebuf[k], sizeof linebuf[k], &junk);
                    }
                }
            }
        }
        json_free(root);

        if (best < 0) {
            constant++;
            fprintf(stderr, "  %d CONSTANT %s\n", done, line);
            fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"CONSTANT\"}\n", line);
        } else if (best == 0) {
            kept++;
            fprintf(stderr, "  %d ALREADY_VARIES %s\n", done, line);
            fprintf(out, "{\"gate\":\"%s\",\"outcome\":\"ALREADY_VARIES\",\"cups\":%d}\n", line, bestd);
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
            }
        }
        fflush(out);
    }
    fprintf(stderr, "wc_refixture: %d gates | refixtured %d | already varies %d | constant %d\n",
            done, improved, kept, constant);
    return 0;
}
