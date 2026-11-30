/* t_port_cron_delivery_preds.c — focused harness for two re-ported cron
 * delivery predicates in src/cron/scheduler_gaps.c.
 *
 * Reads JSON lines:
 *   {"fn":"seed","is_dm":0|1,"user_id":<string|null>}
 *   {"fn":"notify","cfg":<json-string>}   (cfg string is a JSON object or "null")
 * Emits {"fn":..., "in":<echo>, "out":0|1}.
 * The oracle ast-extracts the LIVE Python defs and replays on the echoed input.
 *
 * Gate:
 *   bash tests/run_one_oracle.sh cron_delivery_preds \
 *     oracle_cron_delivery_preds.py "" "lib/libjson/json.o"
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* the two functions under test, declared with their new signatures */
int inchannel_seed_allowed(int is_dm, const char *user_id);
int cron_delivery_notify_enabled(const json_t *cfg);

static void jstr(const char *s)
{
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) {
        switch (*p) {
        case '"': fputs("\\\"", stdout); break;
        case '\\': fputs("\\\\", stdout); break;
        case '\n': fputs("\\n", stdout); break;
        case '\r': fputs("\\r", stdout); break;
        case '\t': fputs("\\t", stdout); break;
        default:
            if (*p < 0x20) printf("\\u%04x", *p);
            else putchar(*p);
        }
    }
    putchar('"');
}

int main(void)
{
    char line[8192];
    while (fgets(line, sizeof(line), stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *root = json_parse(line, NULL);
        if (!root) continue;
        /* The record shape is {"fn":...,"in":{...},"out":N}. Reading only the top level meant that after ONE bake --
         * which rewrites the fixture with this harness's own output -- every case saw fn="" and the area recorded
         * nineteen rows carrying `in:{"is_dm":0,"user_id":null}` and answering 0 or 1. The answers tracked which function
         * ran, never the arguments: 19 rows, 2 distinctions. Accept both shapes. */
        json_t *in = json_obj_get(root, "in");
        if (!in || in->type != JSON_OBJECT) in = root;
        const char *fn = json_get_str(in, "fn", "");
        if (!fn[0]) fn = json_get_str(root, "fn", "");
        if (strcmp(fn, "seed") == 0) {
            /* `json_get_bool` answers 0 for a JSON *number* 1, so the documented "is_dm":0|1 form was read as 0 and the
             * harness ECHOED is_dm:0 -- the oracle then graded a case the harness had already rewritten, and reported
             * 0 mismatches for three seed cases that never exercised the DM branch. Accept 1 the way Python's bool()
             * does. */
            int is_dm = json_get_bool(in, "is_dm", 0) || json_get_num(in, "is_dm", 0) != 0;
            const char *uid = json_get_str(in, "user_id", NULL);
            int out = inchannel_seed_allowed(is_dm, uid);
            printf("{\"fn\":\"seed\",\"in\":{\"is_dm\":%d,\"user_id\":", is_dm);
            if (uid) jstr(uid); else fputs("null", stdout);
            printf("},\"out\":%d}\n", out);
        } else if (strcmp(fn, "notify") == 0) {
            /* `cfg` arrives as a JSON STRING holding JSON text (the shape the oracle uses), so it must be PARSED before
             * the predicate sees it. Passing the string straight through made cron_delivery_notify_enabled take the
             * "not an object" branch and answer 1 for every case -- including notify:false, where python answers False.
             * The oracle was passing the string too and raising inside the function, whose except clause also answers
             * True, so both sides agreed on the wrong answer and the whole notify predicate was untested. */
            const char *cfg_text = json_get_str(in, "cfg", NULL);
            json_t *cfg = NULL;
            if (cfg_text && *cfg_text && strcmp(cfg_text, "null") != 0)
                cfg = json_parse(cfg_text, NULL);      /* owned */
            int out = cron_delivery_notify_enabled(cfg);
            printf("{\"fn\":\"notify\",\"in\":{\"cfg\":");
            if (cfg) { char *s = json_dumps(cfg, 0); if (s) { fputs(s, stdout); free(s); } else fputs("null", stdout); }
            else fputs("null", stdout);
            printf("},\"out\":%d}\n", out);
            json_free(cfg);
        }
        json_free(root);
    }
    return 0;
}
