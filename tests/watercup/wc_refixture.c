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

static int cups_of(const char *out, char cups[][160], int cap) {
    int n = 0;
    const char *p = out;
    while (*p && n < cap) {
        const char *e = p;
        while (*e && *e != '\n') e++;
        size_t len = (size_t)(e - p);
        if (len > 159) len = 159;   /* keep the head of a long JSON answer */
        /* A cup is a hex token; "usage: ..." and any other chatter must not count,
         * or a harness that refuses its arguments looks like a varying answer.
         * Measured: the singleton "0" set was accepted as 2 cups, and the gate then
         * reported NON-DISCRIMINATING when the real runner judged it. */
        /* A cup is whatever the harness printed -- a hex digest for most gates, a
         * JSON blob for others (measured: format_profile_label's answer starts with
         * "{"). Requiring hex threw those away and reported a live gate as CONSTANT.
         * Only the harness's own diagnostics are excluded, because a "usage:" line is
         * argument trouble rather than an answer. */
        int hexish = !(len >= 6 && (strncmp(p, "usage:", 6) == 0 ||
                                    strncmp(p, "error:", 6) == 0 ||
                                    strncmp(p, "ERROR", 5) == 0));
        if (hexish && len > 0) {
            memcpy(cups[n], p, len);
            cups[n][len] = '\0';
            /* trim a trailing CR */
            if (len && cups[n][len - 1] == '\r') cups[n][len - 1] = '\0';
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
            /* singletons, then mirrored pairs */
            for (int a = 0; a < NPOOL && best < 0; a++) {
                for (int i = 0; i < 5; i++) argp[i] = (char *)POOL[a];
                if (run_harness(exe, label, argp, 5, buf, sizeof buf) != 0) continue;
                int nc = cups_of(buf, cups, MAX_IN);
                if (distinct(cups, nc) > 1) {
                    best = 1; bestn = 5; bestd = distinct(cups, nc);
                    for (int i = 0; i < 5; i++) snprintf(chosen[i], sizeof chosen[i], "%s", POOL[a]);
                }
            }
            for (int a = 0; a < NPOOL && best < 0; a++) {
                int b = NPOOL - 1 - a;
                argp[0] = (char *)POOL[a]; argp[1] = (char *)POOL[b];
                argp[2] = (char *)POOL[a]; argp[3] = (char *)POOL[b]; argp[4] = (char *)POOL[a];
                if (run_harness(exe, label, argp, 5, buf, sizeof buf) != 0) continue;
                int nc = cups_of(buf, cups, MAX_IN);
                if (distinct(cups, nc) > 1) {
                    best = 1; bestn = 5; bestd = distinct(cups, nc);
                    for (int i = 0; i < 5; i++) snprintf(chosen[i], sizeof chosen[i], "%s", argp[i]);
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
