/* gate: real__agent_model_metadata_py___note_if_connect_timeout
 *
 * Fixture: {"exc":"httpx.ConnectTimeout","url":"..."}. Calls the composition, then reports what
 * the blackhole cache looks like: "<0|1>;len=<n>". The point is that a READ timeout leaves the
 * cache EMPTY -- writing off an endpoint that answered slowly would skip a healthy provider.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern void mm_note_if_connect_timeout(const char *exc_type, const char *base_url);
extern bool mm_endpoint_blackholed(const char *base_url);
extern void mm_blackhole_clear(void);
extern size_t mm_blackhole_size(void);

int main(int argc, char **argv) {
    if (argc < 3) { fputs("usage: harness _note_if_connect_timeout <fixture-json>...", stderr); putchar(10); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_note_if_connect_timeout");
        json_t *spec = json_parse(argv[i], NULL);
        mm_blackhole_clear();
        const char *url = spec ? json_get_str(spec, "url", "") : "";
        mm_note_if_connect_timeout(spec ? json_get_str(spec, "exc", "") : "", url);
        char buf[64];
        snprintf(buf, sizeof buf, "%d;len=%zu", mm_endpoint_blackholed(url) ? 1 : 0, mm_blackhole_size());
        WCUP_VALSTR(buf);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        mm_blackhole_clear();
        json_free(spec);
        WCUP_END("_note_if_connect_timeout");
    }
    return 0;
}
