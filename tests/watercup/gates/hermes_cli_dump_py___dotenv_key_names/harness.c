/* gate: wired */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"


#include <sys/stat.h>
#include <unistd.h>
extern char *dp_dotenv_key_names_file(const char *path);
static void run_one(const char *arg) {
    WCUP_BEGIN("dp_dotenv_key_names_file");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    static long counter = 0;
    counter++;
    char path[1024];
    snprintf(path, sizeof(path), "%s/wc_dotenv_%ld_%ld.env", td, (long)getpid(), counter);
    const json_t *ev = fx ? json_obj_get(fx, "exists") : NULL;
    if (!(ev && ev->type == JSON_BOOL && !ev->bool_val)) {
        const json_t *hv = fx ? json_obj_get(fx, "content_hex") : NULL;
        const char *hex = (hv && hv->type == JSON_STRING && hv->str_val) ? hv->str_val : "";
        FILE *f = fopen(path, "wb");
        if (f) {
            for (size_t i = 0; hex[i] && hex[i+1]; i += 2) {
                int hi = (hex[i]>='0'&&hex[i]<='9') ? hex[i]-'0' : (hex[i]>='a'?hex[i]-'a'+10:hex[i]-'A'+10);
                int lo = (hex[i+1]>='0'&&hex[i+1]<='9') ? hex[i+1]-'0' : (hex[i+1]>='a'?hex[i+1]-'a'+10:hex[i+1]-'A'+10);
                fputc((hi<<4)|lo, f);
            }
            fclose(f);
        }
    }
    char *r = dp_dotenv_key_names_file(path);
    WCUP_VALSTR(r ? r : "null");
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("dp_dotenv_key_names_file");
    free(r);
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
