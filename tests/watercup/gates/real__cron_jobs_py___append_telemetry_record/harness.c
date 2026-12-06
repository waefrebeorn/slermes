/* gate: _append_telemetry_record core -- pack "<recent dump>|<file content>" */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <direct.h>
#include "watercup.h"
#include "json.h"
extern void cronjobs_append_telemetry_core(const char *dir, const char *filename,
                                           const json_t *entry, json_t *recent);
static void unescape_nl(char *s) {
    char *r = s, *w = s;
    while (*r) {
        if (r[0] == '\\' && r[1] == 'n') { *w++ = '\n'; r += 2; }
        else *w++ = *r++;
    }
    *w = '\0';
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    mkdir("tel", 0755);
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_append_telemetry_record");
        const char *fix = argv[i];
        const char *b1 = strchr(fix, '|');
        const char *b2 = b1 ? strchr(b1 + 1, '|') : NULL;
        char pack[16384];
        if (!b1 || !b2) { snprintf(pack, sizeof(pack), "badfixture"); }
        else {
            char *err = NULL;
            char *es = strndup(fix, (size_t)(b1 - fix));
            char *rs = strndup(b1 + 1, (size_t)(b2 - (b1 + 1)));
            char *pre = strdup(b2 + 1);
            unescape_nl(pre);
            json_t *entry = json_parse(es, &err);
            json_t *recent = json_parse(rs, &err);
            remove("tel/out.jsonl");
            if (pre[0]) { FILE *f = fopen("tel/out.jsonl", "wb"); if (f) { for (char *q = pre; *q; q++) { if (*q == '\n') fputc('\r', f); fputc(*q, f); } fclose(f); } }
            cronjobs_append_telemetry_core("tel", "out.jsonl", entry, recent);
            char *rdump = recent ? json_dumps_default(recent) : NULL;
            char fbuf[8192];
            fbuf[0] = '\0';
            FILE *f = fopen("tel/out.jsonl", "rb");
            if (f) { size_t n = fread(fbuf, 1, sizeof(fbuf) - 1, f); fbuf[n] = '\0'; fclose(f); }
            char *w = fbuf;
            for (char *p = fbuf; *p; p++) {
                if (p[0] == '\r' && p[1] == '\n') { *w++ = '|'; p++; }
                else if (*p == '\n') *w++ = '|';
                else *w++ = *p;
            }
            *w = '\0';
            snprintf(pack, sizeof(pack), "%s|%s", rdump ? rdump : "null", fbuf);
            free(rdump); free(es); free(rs); free(pre);
            if (entry) json_free(entry);
            if (recent) json_free(recent);
            free(err);
        }
        WCUP_VALSTR(pack);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_append_telemetry_record");
    }
    return 0;
}
