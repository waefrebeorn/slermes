/* gate: agent_learning_graph_render_py__total (wired) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"

extern int learning_graph_render_bucket_total(const char *bucket_json);

static void run_one(const char *arg) {
    WCUP_BEGIN("learning_graph_render_bucket_total");
    int r = learning_graph_render_bucket_total(arg);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", r);
    WCUP_VALSTR(buf);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("learning_graph_render_bucket_total");
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
