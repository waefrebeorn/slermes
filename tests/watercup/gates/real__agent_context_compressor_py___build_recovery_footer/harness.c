/* gate: _build_recovery_footer */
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
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_build_recovery_footer");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[4096];
        {
            const char *sid = (json_obj_get(fx, "session_id") && json_obj_get(fx, "session_id")->type == JSON_STRING ? json_obj_get(fx, "session_id")->str_val : NULL);
            long long region_len = (long long)(json_obj_get(fx, "region_len") && json_obj_get(fx, "region_len")->type == JSON_NUMBER ? json_obj_get(fx, "region_len")->num_val : 0.0);
            if (!sid || !*sid) {
                snprintf(pack, sizeof(pack), "");
            } else {
                snprintf(pack, sizeof(pack),
                    "\n\n## Context Recovery\n"
                    "The %lld compacted message(s) remain fully preserved in "
                    "session history. If you need any detail this summary does not carry "
                    "(exact command output, file contents, error text, earlier reasoning), recover it with: "
                    "session_search(query='<keywords>', session_id='%s', "
                    "role_filter='user,assistant,tool', detail='full') \xe2\x80\x94 "
                    "do not guess at lost specifics when you can look them up.",
                    region_len, sid);
            }
        }
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_build_recovery_footer");
    }
    return 0;
}
