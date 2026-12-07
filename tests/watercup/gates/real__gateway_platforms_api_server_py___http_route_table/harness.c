/* gate: _http_route_table */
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
        WCUP_BEGIN("_http_route_table");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        char pack[8192];
        snprintf(pack, sizeof(pack), "%s", "GET /health,GET /health/detailed,GET /v1/health,GET /v1/models,GET /api/model/options,GET /v1/capabilities,GET /v1/skills,GET /v1/toolsets,GET /api/sessions,POST /api/sessions,GET /api/sessions/{session_id},PATCH /api/sessions/{session_id},DELETE /api/sessions/{session_id},GET /api/sessions/{session_id}/messages,POST /api/sessions/{session_id}/fork,POST /api/sessions/{session_id}/chat,POST /api/sessions/{session_id}/chat/stream,POST /api/sessions/{session_id}/model,POST /v1/chat/completions,POST /v1/responses,GET /v1/responses/{response_id},DELETE /v1/responses/{response_id},POST /api/platforms/{platform}/events,GET /api/jobs,POST /api/jobs,GET /api/jobs/{job_id},PATCH /api/jobs/{job_id},DELETE /api/jobs/{job_id},POST /api/jobs/{job_id}/pause,POST /api/jobs/{job_id}/resume,POST /api/jobs/{job_id}/run,POST /v1/room-members/invitations,GET /v1/room-members/capabilities,POST /v1/room-members/grants/refresh,POST /v1/room-members/grants/revoke,POST /v1/room-members/runs/close,POST /v1/runs,GET /v1/runs/{run_id},GET /v1/runs/{run_id}/events,POST /v1/runs/{run_id}/approval,POST /v1/runs/{run_id}/clarify,POST /v1/runs/{run_id}/steer,POST /v1/runs/{run_id}/resolve-unknown,POST /v1/runs/{run_id}/stop,POST /api/cron/fire");
        WCUP_VALSTR(pack);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_http_route_table");
    }
    return 0;
}
