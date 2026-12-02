/* Oracle harness for tools/skill_provenance.py port.
 * Verifies the EXISTING port in lib/libskillusage/skill_provenance.c against
 * the live Python module. Reads fixture (argv[1]): {"ops":[...]}.
 *
 * NOTE: the existing C port uses a process-global origin (not _Thread_local),
 * while Python's ContextVar is per-context. For a single sequential op stream
 * the semantics are identical, which is what this oracle exercises.
 *
 * Emits one JSONL row per op ({"i":n,"op":"...","out":...}); set/reset answer null, get answers the origin,
 * is_bg answers a bool. Per-op rows, not one array, so record_expected.py can record the answers and bake
 * can count cases the same way it does for every other area.
 */
#include "skill_provenance.h"
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1); if (!buf) { fclose(f); return NULL; }
    fread(buf, 1, (size_t)n, f); buf[n] = '\0'; fclose(f);
    return buf;
}

static char *read_stdin(void) {
    size_t cap = 1 << 16, len = 0;
    char *buf = malloc(cap);
    if (!buf) return NULL;
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, stdin)) > 0) {
        len += n;
        if (len + 1 >= cap) {
            char *grow = realloc(buf, cap * 2);
            if (!grow) { free(buf); return NULL; }
            buf = grow;
            cap *= 2;
        }
    }
    buf[len] = '\0';
    return buf;
}

int main(int argc, char **argv) {
    /* argv[1] when the baker passes a path, stdin when the sweep pipes the fixture. */
    char *src = (argc >= 2) ? read_file(argv[1]) : read_stdin();
    if (!src) { fprintf(stderr, "usage: %s <fixture>\n", argv[0]); return 1; }
    skill_provenance_token_t stack[64];
    int sp = 0;
    size_t i = 0;

    {
        char *line = src;
        while (line && *line) {
            char *nl = strchr(line, '\n');
            if (nl) *nl = '\0';
            char *opk = strstr(line, "\"op\"");
            if (opk) {
                opk = strchr(opk + 4, ':');
                if (!opk) { line = nl ? nl + 1 : NULL; continue; }
                opk++;
                while (*opk == ' ' || *opk == '\t') opk++;
                char opbuf[32];
                size_t n = 0;
                if (*opk == '"') opk++;
                while (*opk && *opk != '"' && n < sizeof(opbuf) - 1) opbuf[n++] = *opk++;
                opbuf[n] = '\0';
                const char *op = opbuf;

                char originbuf[128];
                originbuf[0] = '\0';
                char *ok = strstr(line, "\"origin\"");
                if (ok) {
                    ok = strchr(ok + 8, ':');
                    if (ok) {
                        ok++;
                        while (*ok == ' ' || *ok == '\t') ok++;
                        if (*ok == '"') ok++;
                        size_t m = 0;
                        while (*ok && *ok != '"' && m < sizeof(originbuf) - 1) originbuf[m++] = *ok++;
                        originbuf[m] = '\0';
                    }
                }
                const char *origin = originbuf;
            if (strcmp(op, "set") == 0) {
                skill_provenance_token_t t = skill_provenance_set(origin);
                if (sp < 64) stack[sp++] = t;
                printf("{\"i\":%zu,\"op\":\"set\",\"out\":null}\n", i);
            } else if (strcmp(op, "reset") == 0) {
                if (sp > 0) skill_provenance_reset(stack[--sp]);
                printf("{\"i\":%zu,\"op\":\"reset\",\"out\":null}\n", i);
            } else if (strcmp(op, "get") == 0) {
                printf("{\"i\":%zu,\"op\":\"get\",\"out\":\"%s\"}\n", i, skill_provenance_get());
            } else if (strcmp(op, "is_bg") == 0) {
                printf("{\"i\":%zu,\"op\":\"is_bg\",\"out\":%s}\n", i,
                       skill_provenance_is_background_review() ? "true" : "false");
            }
                i++;
            }
            line = nl ? nl + 1 : NULL;
        }
    }
    free(src);
    return 0;
}
