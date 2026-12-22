/**
 * port_api_server.c — Port of Python: gateway/platforms/api_server.py
 *
 * Real C implementations for API server handlers.
 */

#include "slermes_logger.h"
#include "slermes_gateway_webhook.h"
#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "noc_w5_slermesconst_b6148b.h"

/* Port of Python: handle_cron_fire */
void handle_cron_fire(json_t *request)
{
    if (!request) {
        slermes_log(LOG_WARNING, "port", "handle_cron_fire: null request");
        return;
    }
    const char *job_id = json_node_get_string(json_object_get(request, "job_id"));
    slermes_log(LOG_INFO, "port", "handle_cron_fire: job=%s",
               job_id ? job_id : "(unknown)");

    if (job_id) {
        char cmd[4096];
        { char *_q = hcsstuck_shlex_quote(job_id); snprintf(cmd, sizeof(cmd), "slermes cron run %s 2>&1", _q ? _q : ""); free(_q); }
        FILE *fp = popen(cmd, "r");
        if (fp) {
            char line[1024];
            while (fgets(line, sizeof(line), fp)) {
                slermes_log(LOG_DEBUG, "port", "cron: %s", line);
            }
            pclose(fp);
        } else {
            slermes_log(LOG_ERROR, "port", "handle_cron_fire: failed to run job %s", job_id);
        }
    }
}

/* Port of Python: _handle_cron_fire */
void _handle_cron_fire(void *ctx)
{
    if (!ctx) {
        slermes_log(LOG_WARNING, "port", "_handle_cron_fire: null context");
        return;
    }
    slermes_log(LOG_INFO, "port", "_handle_cron_fire: dispatching cron event");
    handle_cron_fire((json_t *)ctx);
}
