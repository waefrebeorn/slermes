/* gate: real_profile_data_dir
 *
 * The stub returned "/home/user/.config/<browser>" for every browser on every platform, and for an
 * UNKNOWN browser it invented a path where the reference returns None (fail closed). This gate asks
 * the pure composition question: given (browser, system), which path? Environment prefixes are
 * normalised on both sides because the two processes do not necessarily share them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *real_profile_data_dir(const char *browser, const char *system);

static void replace_all(char *s, size_t cap, const char *needle, const char *repl)
{
    if (!needle || !*needle) return;
    size_t nl = strlen(needle), rl = strlen(repl);
    char *hit;
    while ((hit = strstr(s, needle)) != NULL) {
        size_t tail = strlen(hit + nl);
        if ((size_t)(hit - s) + rl + tail + 1 > cap) return;
        memmove(hit + rl, hit + nl, tail + 1);
        memcpy(hit, repl, rl);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) { fprintf(stderr, "bad fixture\n"); return 2; }
        json_t *jb = json_obj_get(obj, "browser"), *js = json_obj_get(obj, "system");
        const char *browser = (jb && jb->str_val) ? jb->str_val : "";
        const char *system = (js && js->str_val) ? js->str_val : "Windows";
        WCUP_BEGIN("real_profile_data_dir");
        char *p = real_profile_data_dir(browser, system);
        char line[2048];
        snprintf(line, sizeof line, "b=%s;sys=%s;p=%s", browser, system, p ? p : "<NULL>");
        /* No token normalisation: the reference composes from USERPROFILE/LOCALAPPDATA, which both
         * processes read from the same OS. Tokenising them made the cup depend on WHICH env var the
         * harness happened to see -- the exact class of bug that hid the real answer twice already. */
        if (getenv("WCUP_DEBUG")) fprintf(stderr, "LINE=%s\n", line);
        WCUP_VALSTR(line);
        free(p);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("real_profile_data_dir");
    }
    return 0;
}
