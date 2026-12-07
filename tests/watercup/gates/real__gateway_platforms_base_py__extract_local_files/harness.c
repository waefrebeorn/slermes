/* gate: extract_local_files */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "json.h"
extern void gw_extract_local_core(const char *content, const json_t *existing, char *out, size_t out_size);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("extract_local_files");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        {
            const char *root = "C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_extract_root";
            char cmd[1024];
            snprintf(cmd, sizeof(cmd), "mkdir -p %s/outside", root);
            system(cmd);
            json_t *files = json_obj_get(fx, "files");
            if (files && files->type == JSON_ARRAY) {
                for (size_t i = 0; i < files->c.count; i++) {
                    json_t *fe = files->c.items[i];
                    if (fe && fe->type == JSON_STRING && fe->str_val) {
                        char fpath[1024];
                        snprintf(fpath, sizeof(fpath), "%s/%s", root, fe->str_val);
                        FILE *fh = fopen(fpath, "w");
                        if (fh) { fputs("x", fh); fclose(fh); }
                    }
                }
            }
        }
        char el[16384];
        {
            json_t *exist = json_array();
            json_t *files = json_obj_get(fx, "files");
            const char *root = "C:/Users/eman5/AppData/Local/hermes/cache/scratch/wc_extract_root";
            if (files && files->type == JSON_ARRAY) {
                for (size_t i = 0; i < files->c.count; i++) {
                    json_t *fe = files->c.items[i];
                    if (fe && fe->type == JSON_STRING && fe->str_val) {
                        char *exp = NULL;
                        size_t el2 = strlen(root) + strlen(fe->str_val) + 2;
                        exp = malloc(el2);
                        if (exp) {
                            snprintf(exp, el2, "%s/%s", root, fe->str_val);
                            if (strchr(fx ? "" : "", 0)) {}
                            json_t *node = json_string(exp);
                            /* expand ~ not used in fixtures */
                            json_append(exist, node);
                            free(exp);
                        }
                    }
                }
            }
            gw_extract_local_core(json_obj_get(fx, "content") && json_obj_get(fx, "content")->type == JSON_STRING ? json_obj_get(fx, "content")->str_val : NULL, exist, el, sizeof(el));
            json_free(exist);
        }
        char pack[16384];
        snprintf(pack, sizeof(pack), "%s", el);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("extract_local_files");
    }
    return 0;
}
