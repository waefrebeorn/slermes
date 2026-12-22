/* gate: _db_path
 * Wired harness: calls verify_db_path (verification_evidence.c)
 * and renders the basename, mirroring the twin's .name render
 * (the home prefix itself is identity-owned: Python
 * get_hermes_home() vs slermes hermes_home_dir).
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
#include "verification_evidence.h"
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_db_path");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char *p = verify_db_path();
        const char *base = p ? p : "";
        const char *slash = strrchr(base, '/');
        const char *bslash = strrchr(base, '\\');
        if (bslash && (!slash || bslash > slash)) slash = bslash;
        if (slash) base = slash + 1;
        char pack[256];
        snprintf(pack, sizeof(pack), "%s", base);
        WCUP_VALSTR(pack);
        free(p);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_db_path");
    }
    return 0;
}
