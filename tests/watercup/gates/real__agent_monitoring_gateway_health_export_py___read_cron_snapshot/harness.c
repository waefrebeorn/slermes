/* gate: real__agent_monitoring_gateway_health_export_py___read_cron_snapshot
 * links the REAL C port: src/agent/monitoring/monitoring_health_export.c::he_read_cron_snapshot
 * LIVE twin: agent/monitoring/gateway_health_export.py::_read_cron_snapshot
 *
 * OBSERVABLE = THE SET OF METRIC NAMES, sorted. The snapshot's VALUES are live floats (heartbeat_age_seconds
 * and last_success_age_seconds move every read), so a value cup can never match; the metric NAMES are stable,
 * and whether they are present at all is exactly what the port gets wrong today (it answers "{}").
 *
 * The previous gate pointed at c_fn "_read_cron_snapshot" (no such C symbol) with one sentinel fixture
 * {"expected": "cron-snap"} -- a STUB_GATE that could never measure anything.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "json.h"

char *he_read_cron_snapshot(void);

static int cmpstr(const void *a, const void *b) {
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

int main(int argc, char **argv) {
    (void)argv;
    if (argc < 2) return 2;
    WCUP_BEGIN("_read_cron_snapshot");
    char *raw = he_read_cron_snapshot();
    json_t *snap = raw ? json_parse(raw, NULL) : NULL;
    const char *names[64];
    int n = 0;
    json_t *metrics = snap ? json_obj_get(snap, "metrics") : NULL;
    if (metrics && metrics->type == JSON_ARRAY) {
        for (size_t i = 0; i < metrics->c.count && n < 64; i++) {
            json_t *m = metrics->c.items[i];
            json_t *nm = m ? json_obj_get(m, "name") : NULL;
            if (nm && nm->type == JSON_STRING && nm->str_val) names[n++] = nm->str_val;
        }
    }
    qsort((void *)names, (size_t)n, sizeof names[0], cmpstr);
    char joined[4096];
    size_t off = 0;
    for (int i = 0; i < n && off + 2 < sizeof joined; i++)
        off += (size_t)snprintf(joined + off, sizeof joined - off, "%s%s", i ? "," : "", names[i]);
    if (!n) joined[0] = '\0';
    WCUP_VALSTR(joined);
    if (snap) json_free(snap);
    free(raw);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("_read_cron_snapshot");
    return 0;
}
