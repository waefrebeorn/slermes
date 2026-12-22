/* gate: _is_temp_script_path
 * Wired harness: builds the token under the same tempdir env
 * chain the twin's tempfile.gettempdir() uses (TMPDIR, TEMP,
 * TMP) and calls verify_is_temp_script_path
 * (verification_evidence.c). The previous harness echoed the
 * fixture expected field. Root kinds mirror the twin.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"
#include "slermes_json.h"
extern bool verify_is_temp_script_path(const char *token, const char *root);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_is_temp_script_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        const char *tmpdir = getenv("TMPDIR");
        if (!tmpdir || !*tmpdir) tmpdir = getenv("TEMP");
        if (!tmpdir || !*tmpdir) tmpdir = getenv("TMP");
        if (!tmpdir || !*tmpdir) tmpdir = "/tmp";
        const json_t *nv = fx ? json_obj_get(fx, "name") : NULL;
        const char *name = (nv && nv->type == JSON_STRING && nv->str_val && nv->str_val[0])
                               ? nv->str_val : "hermes-verify-x.py";
        char token[1024];
        snprintf(token, sizeof(token), "%s/%s", tmpdir, name);
        const json_t *rv = fx ? json_obj_get(fx, "root") : NULL;
        const char *rk = (rv && rv->type == JSON_STRING && rv->str_val) ? rv->str_val : "";
        char root_buf[1024];
        const char *root = NULL;
        if (strcmp(rk, "tempdir") == 0) {
            root = tmpdir;
        } else if (strcmp(rk, "parent") == 0) {
            snprintf(root_buf, sizeof(root_buf), "%s", tmpdir);
            size_t ln = strlen(root_buf);
            while (ln > 1 && (root_buf[ln - 1] == '/' || root_buf[ln - 1] == 92)) root_buf[--ln] = '\0';
            for (size_t k = ln; k > 0; k--) {
                if (root_buf[k - 1] == '/' || root_buf[k - 1] == 92) {
                    root_buf[k - 1] = '\0';
                    break;
                }
            }
            root = root_buf[0] ? root_buf : "/";
        }
        char pack[64];
        snprintf(pack, sizeof(pack), "%s",
                 verify_is_temp_script_path(token, root) ? "True" : "False");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_is_temp_script_path");
    }
    return 0;
}
