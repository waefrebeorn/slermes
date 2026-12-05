/* gate: manual_chrome_debug_command
 *
 * The cup is an explicit canonical line, "p=<port>;sys=<system>;r=<result>" with <none> for the
 * reference's None -- str(None) alone conflated a missing answer with an empty one. The Hermes
 * home prefix inside the result is an environment fact, not behaviour, so it is normalised to
 * <HOME> on both sides.
 *
 * Fixtures are JSON objects: {"port": 9222, "system": "Darwin"}.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

extern char *bcd_manual_chrome_debug_command(long port, const char *system);
extern void hermes_get_home(char *buf, size_t sz);

static void home_norm(char *s) {
    char home[1024]; hermes_get_home(home, sizeof home);
    size_t hl = strlen(home);
    if (!hl) return;
    char *hit;
    while ((hit = strstr(s, home)) != NULL) {
        size_t tail = strlen(hit + hl);
        memmove(hit + 6, hit + hl, tail + 1);
        memcpy(hit, "<HOME>", 6);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <json-object>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        char *err = NULL;
        json_t *obj = json_parse(argv[i], &err);
        if (!obj || obj->type != JSON_OBJECT) {
            fprintf(stderr, "bad fixture (need a JSON object): %s\n", argv[i]);
            if (err) free(err);
            return 2;
        }
        json_t *jp = json_obj_get(obj, "port");
        json_t *js = json_obj_get(obj, "system");
        long port = 9222;
        if (jp && jp->type == JSON_NUMBER) port = (long)jp->num_val;
        else if (jp && jp->type == JSON_STRING && jp->str_val) port = strtol(jp->str_val, NULL, 10);
        const char *system = (js && js->type == JSON_STRING && js->str_val) ? js->str_val : "";
        WCUP_BEGIN("manual_chrome_debug_command");
        char *r = bcd_manual_chrome_debug_command(port, system[0] ? system : NULL);
        char line[4096];
        if (r) {
            home_norm(r);
            snprintf(line, sizeof line, "p=%ld;sys=%s;r=%s", port, system, r);
        } else {
            snprintf(line, sizeof line, "p=%ld;sys=%s;r=<none>", port, system);
        }
        WCUP_VALSTR(line);
        free(r);
        json_free(obj);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("manual_chrome_debug_command");
    }
    return 0;
}
