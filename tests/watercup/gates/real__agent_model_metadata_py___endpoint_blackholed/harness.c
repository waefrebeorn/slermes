/* gate: real__agent_model_metadata_py___endpoint_blackholed
 *
 * Fixture: {"ttl":30,"notes":[{"url":..,"age":0}],"check":"<url>","now":0}.
 * Both sides get a controllable clock and TTL, then the harness prints "<0|1>;len=<entries>".
 * len is what proves the EXPIRY DELETES the entry (the reference does `del cache[key]`), and ttl
 * <= 0 must disable the check WITHOUT touching the cache.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern bool mm_endpoint_blackholed(const char *base_url);
extern void mm_note_endpoint_blackholed(const char *base_url);
extern void mm_blackhole_set_ttl(double ttl);
extern void mm_blackhole_set_clock_ns(double ns);
extern void mm_blackhole_clear(void);
extern size_t mm_blackhole_size(void);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness _endpoint_blackholed <fixture-json>...", stderr); putchar(10); return 2; }
    const double BASE_NS = 5e11;   /* arbitrary monotonic origin */
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_endpoint_blackholed");
        json_t *spec = json_parse(argv[i], NULL);
        mm_blackhole_clear();
        mm_blackhole_set_ttl(spec ? json_get_num(spec, "ttl", 30) : 30);
        json_t *notes = spec ? json_obj_get(spec, "notes") : NULL;
        for (size_t q = 0; notes && q < notes->c.count; q++) {
            json_t *n = notes->c.items[q];
            mm_blackhole_set_clock_ns(BASE_NS - json_get_num(n, "age", 0) * 1e9);
            mm_note_endpoint_blackholed(json_get_str(n, "url", ""));
        }
        double at = spec ? json_get_num(spec, "now", 0) : 0;
        mm_blackhole_set_clock_ns(BASE_NS + at * 1e9);
        int r = mm_endpoint_blackholed(spec ? json_get_str(spec, "check", "") : "") ? 1 : 0;
        char buf[64];
        snprintf(buf, sizeof buf, "%d;len=%zu", r, mm_blackhole_size());
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        json_free(spec);
        WCUP_END("_endpoint_blackholed");
    }
    return 0;
}
