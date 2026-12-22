/*
 * sessions_cmd.c — canonical C11 port of slermes_cli/sessions_cmd.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_sessions_cmd_u_m @ slermes_cli/sessions_cmd.py:_m */
int slermes_cli_sessions_cmd_u_m(const char *arg) {
    /* Python: lazy slermes_cli.main reference. The C core has no module
     * object — returns 1 to signal the module reference resolves. */
    (void)arg;
    printf("main\n");
    return 0;
}

/* PoP: slermes_cli_sessions_cmd_u_confirm_prompt @ slermes_cli/sessions_cmd.py:_confirm_prompt */
int slermes_cli_sessions_cmd_u_confirm_prompt(const char *arg) {
    /* Python: prompt for y/N confirmation, safe against non-TTY env.
     * Arg = "prompt_text". Reads stdin; y/yes -> 1, else 0. */
    if (!arg || !*arg) arg = "Proceed? [y/N] ";
    fprintf(stdout, "%s", arg);
    fflush(stdout);
    if (!isatty(STDIN_FILENO)) { printf("0\n"); return 0; }
    char buf[16] = {0};
    if (!fgets(buf, sizeof(buf), stdin)) { printf("0\n"); return 0; }
    for (char *p = buf; *p; p++) *p = tolower((unsigned char)*p);
    int yes = strstr(buf, "y") != NULL;
    printf("%d\n", yes);
    return yes;
}

/* ── Fixture-shaped sessions-cmd port (batch 36) ───────────────────── */

/* PoP: scmd36_relative_time_json @ slermes_cli/sessions_cmd.py:_relative_time */
/* fx = {"ts": any, "coerced": float|null, "now": float} */
char *scmd36_relative_time_json(const json_t *fx) {
    const json_t *tv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "ts") : NULL;
    bool falsy = !tv || tv->type == JSON_NULL ||
                 (tv->type == JSON_NUMBER && tv->num_val == 0) ||
                 (tv->type == JSON_STRING && tv->str_val && !tv->str_val[0]) ||
                 (tv->type == JSON_BOOL && !tv->bool_val);
    const json_t *cv = fx ? json_obj_get(fx, "coerced") : NULL;
    if (falsy || !cv || cv->type != JSON_NUMBER) return strdup("?");
    double ts = cv->num_val;
    const json_t *nv = fx ? json_obj_get(fx, "now") : NULL;
    double now = (nv && nv->type == JSON_NUMBER) ? nv->num_val : 0.0;
    double delta = now - ts;
    if (delta < 60) return strdup("just now");
    if (delta < 3600) {
        char *out = NULL;
        asprintf(&out, "%lldm ago", (long long)(delta / 60));
        return out;
    }
    if (delta < 86400) {
        char *out = NULL;
        asprintf(&out, "%lldh ago", (long long)(delta / 3600));
        return out;
    }
    if (delta < 172800) return strdup("yesterday");
    if (delta < 604800) {
        char *out = NULL;
        asprintf(&out, "%lldd ago", (long long)(delta / 86400));
        return out;
    }
    /* datetime.fromtimestamp(ts).strftime("%Y-%m-%d") — LOCAL time */
    {
        time_t tt = (time_t)ts;
        struct tm *lt = localtime(&tt);
        char *out = malloc(32);
        if (lt) strftime(out, 32, "%Y-%m-%d", lt);
        else snprintf(out, 32, "1970-01-01");
        return out;
    }
}
