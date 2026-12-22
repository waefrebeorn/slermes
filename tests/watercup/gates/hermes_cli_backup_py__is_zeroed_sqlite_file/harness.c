/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


#include <sys/stat.h>
#include <unistd.h>
extern bool bk_is_zeroed_sqlite_file(const char *path, long probe_bytes);
static int hexval(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}
static void run_one(const char *arg) {
    WCUP_BEGIN("bk_is_zeroed_sqlite_file");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    char path[1024];
    snprintf(path, sizeof(path), "%s/wc_zeroed_%ld_%ld.db", td, (long)getpid(), counter);
    const json_t *ev = fx ? json_obj_get(fx, "exists") : NULL;
    bool exists = !(ev && ev->type == JSON_BOOL && !ev->bool_val);
    if (exists) {
        const json_t *hv = json_obj_get(fx, "content_hex");
        const char *hex = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
        FILE *f = fopen(path, "wb");
        if (f) {
            for (size_t i = 0; hex[i] && hex[i+1]; i += 2) {
                int hi = hexval((unsigned char)hex[i]);
                int lo = hexval((unsigned char)hex[i+1]);
                if (hi < 0 || lo < 0) break;
                fputc((hi << 4) | lo, f);
            }
            fclose(f);
        }
    }
    const json_t *pv = fx ? json_obj_get(fx, "probe_bytes") : NULL;
    long probe = (pv && pv->type == JSON_NUMBER) ? (long)pv->num_val : 100;
    bool r = bk_is_zeroed_sqlite_file(path, probe);
    WCUP_VALSTR(r ? "true" : "false");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("bk_is_zeroed_sqlite_file");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
