/* Gate: how deep can libjson parse before refusing?
 *
 * This exists because the depth cap is invisible to every other gate in the tree: the deepest nesting in any fixture is
 * 15, so a 256 cap and a 5,120 cap measure identically. The port was silently stricter than CPython's json for years
 * and nothing could see it.
 *
 * Contract, measured against CPython on this box (see the oracle):
 *   depth <= LIBJSON_MAX_DEPTH   -> parsed true
 *   depth  > LIBJSON_MAX_DEPTH   -> parsed false, and the process must SURVIVE (clean NULL, never a stack overflow)
 *
 * The cases deliberately sit on both sides of the boundary plus the far side CPython also rejects, so lowering the cap
 * turns this red instead of quietly shrinking what the tree can read.
 */
#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    char line[1 << 16];
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (fgets(line, sizeof line, stdin)) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        json_t *iv = json_obj_get(in, "in");          /* the case payload, not the envelope */
        json_t *dv = iv ? json_obj_get(iv, "depth") : NULL;
        long long d = (dv && dv->type == JSON_NUMBER) ? (long long)dv->num_val : 0;
        json_free(in);
        if (d < 0) d = 0;
        if (d > 40000) d = 40000;
        char *buf = malloc((size_t)(2 * d) + 1);
        if (!buf) return 1;
        memset(buf, '[', (size_t)d);
        memset(buf + d, ']', (size_t)d);
        buf[2 * (size_t)d] = 0;
        char *err = NULL;
        json_t *v = json_parse(buf, &err);
        printf("{\"func\":\"parse_depth\",\"in\":{\"depth\":%lld},\"out\":{\"parsed\":%s}}\n",
               d, v ? "true" : "false");
        fflush(stdout);
        json_free(v);
        free(err);
        free(buf);
    }
    return 0;
}
