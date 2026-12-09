/* gate: _write_web_ui_build_stamp */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <strings.h>
#include <ctype.h>
#include "watercup.h"
#include "json.h"
extern int gw_restart_pending_core(const char *marker_path);
extern char *main_u_write_web_ui_build_stamp(const char *project_root, const char *web_dir);
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_write_web_ui_build_stamp");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        /* Wired: call the real port (retired-stub mirror) and
         * render the hook identity it hands the seam, exactly
         * like the twin's recorder stub. The old harness was an
         * echo of a hardcoded pack string. */
        char *hook = main_u_write_web_ui_build_stamp("/proj", "/proj/web");
        char pack[512];
        snprintf(pack, sizeof(pack), "stopped:%s", hook ? hook : "");
        free(hook);
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_write_web_ui_build_stamp");
    }
    return 0;
}
