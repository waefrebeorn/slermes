/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


#include <sys/stat.h>
#include <unistd.h>
extern char *cm_read_cache_models(const char *codex_home);
static void run_one(const char *arg) {
    WCUP_BEGIN("cm_read_cache_models");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    char home[1024];
    snprintf(home, sizeof(home), "%s/wc_cmcache_%ld_%ld", td, (long)getpid(), counter);
    mkdir(home, 0777);
    const json_t *ev = fx ? json_obj_get(fx, "exists") : NULL;
    if (!(ev && ev->type == JSON_BOOL && !ev->bool_val)) {
        const json_t *tv = fx ? json_obj_get(fx, "text_hex") : NULL;
        const char *text = (tv && tv->type == JSON_STRING && tv->str_val) ? tv->str_val : "";
        /* text_hex arm overrides below */
        char path[1200];
        snprintf(path, sizeof(path), "%s/models_cache.json", home);
        FILE *f = fopen(path, "wb");
        if (f) { for (size_t i2 = 0; text[i2] && text[i2+1]; i2 += 2) { int hi = (text[i2]>='0'&&text[i2]<='9') ? text[i2]-'0' : (text[i2]>='a'?text[i2]-'a'+10:text[i2]-'A'+10); int lo = (text[i2+1]>='0'&&text[i2+1]<='9') ? text[i2+1]-'0' : (text[i2+1]>='a'?text[i2+1]-'a'+10:text[i2+1]-'A'+10); fputc((hi<<4)|lo, f); } fclose(f); }
    }
    char *r = cm_read_cache_models(home);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("cm_read_cache_models");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
