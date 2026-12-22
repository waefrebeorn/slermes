/* gate: port__hermes_cli_logs_py__tail_log
 * Wired harness (was a 0-arg traced copy rendering "void").
 * Materializes a temp HERMES_HOME with logs/agent.log from
 * the fixture, captures cli_logs_tail's stdout, normalizes
 * the home path to <HOME>, renders the full captured text.
 * Happy path only (follow=0): the port exit(1)s on error
 * arms (unknown log / missing file / bad filters), mirroring
 * Python sys.exit(1) -- those arms are unmeasured here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <direct.h>
#include "watercup.h"
#include "slermes_json.h"

extern void cli_logs_tail(const char *log_name, int num_lines, int follow,
                          const char *level, const char *session,
                          const char *since, const char *component);

static int hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static char *replace_all(const char *s, const char *from, const char *to) {
    size_t fl = strlen(from), tl = strlen(to);
    size_t cap = strlen(s) + 16;
    char *out = malloc(cap);
    size_t o = 0;
    out[0] = '\0';
    for (const char *p = s; *p;) {
        if (strncmp(p, from, fl) == 0) {
            if (o + tl + 1 > cap) { cap = (o + tl + 1) * 2; out = realloc(out, cap); }
            memcpy(out + o, to, tl); o += tl; p += fl;
        } else {
            if (o + 2 > cap) { cap *= 2; out = realloc(out, cap); }
            out[o++] = *p++;
        }
        out[o] = '\0';
    }
    return out;
}

static const char *fx_str(json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING && v->str_val && *v->str_val) ? v->str_val : NULL;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("cli_logs_tail");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    char tpath[1024];
    const char *td = getenv("TMPDIR");
    if (!td || !td[0]) {
        DWORD tl2 = GetTempPathA(sizeof(tpath), tpath);
        td = (tl2 > 0 && tl2 < sizeof(tpath)) ? tpath : ".";
        if (tl2 >= sizeof(tpath)) td = ".";
    }
    char home[1000];
    snprintf(home, sizeof(home), "%swc_tail_home", td);
    if (home[strlen(home) - 1] == '/' || home[strlen(home) - 1] == 92) home[strlen(home) - 1] = 0;
    mkdir(home);
    char ldir[1100];
    snprintf(ldir, sizeof(ldir), "%s/logs", home);
    mkdir(ldir);
    const char *hx = fx_str(fx, "log_hex");
    if (hx) {
        char lp[1200];
        snprintf(lp, sizeof(lp), "%s/agent.log", ldir);
        FILE *f = fopen(lp, "wb");
        if (f) {
            for (const char *p = hx; p[0] && p[1]; p += 2) {
                unsigned char b = (unsigned char)((hexval(p[0]) << 4) | hexval(p[1]));
                fputc(b, f);
            }
            fclose(f);
        }
    }
    setenv("HERMES_HOME", home, 1);
    const json_t *nv = fx ? json_obj_get(fx, "num_lines") : NULL;
    int num_lines = nv ? (int)json_number_value(nv) : 50;
    fflush(stdout);
    int sv = dup(1);
    FILE *cap = tmpfile();
    if (cap) dup2(fileno(cap), 1);
    cli_logs_tail("agent", num_lines, 0,
                  fx_str(fx, "level"), fx_str(fx, "session"),
                  fx_str(fx, "since"), fx_str(fx, "component"));
    fflush(stdout);
    char capbuf[16384];
    capbuf[0] = '\0';
    if (cap) {
        dup2(sv, 1); close(sv);
        fflush(cap);
        rewind(cap);
        size_t nr = fread(capbuf, 1, sizeof(capbuf) - 1, cap);
        capbuf[nr] = '\0';
        fclose(cap);
    }
    char *norm = replace_all(capbuf, home, "<HOME>");
    WCUP_VALSTR(norm);
    free(norm);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cli_logs_tail");
    free(err);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s cli_logs_tail <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
