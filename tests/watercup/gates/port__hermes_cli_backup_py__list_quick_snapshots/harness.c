/* gate: port__hermes_cli_backup_py__list_quick_snapshots */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "watercup.h"

extern char * hermes_cli_backup_list_quick_snapshots(int limit);

static void mkdir_p(const char *p) {
    char tmp[1024];
    snprintf(tmp, sizeof tmp, "%s", p);
    for (char *q = tmp + 1; *q; q++) {
        if (*q == '/' || *q == '\\') { *q = 0; mkdir(tmp, 0700); *q = '/'; }
    }
    mkdir(tmp, 0700);
}

/* The fixture: three snapshots and two things that must be skipped. */
static void make_fixture(void) {
    const char *home = getenv("SLERMES_HOME");
    if (!home || !*home) home = getenv("HERMES_HOME");
    if (!home || !*home) return;
    char root[1200];
    snprintf(root, sizeof root, "%s/state-snapshots", home);
    char p[1400];
    snprintf(p, sizeof p, "%s/snap-b", root); mkdir_p(p);
    snprintf(p, sizeof p, "%s/snap-a", root); mkdir_p(p);
    snprintf(p, sizeof p, "%s/snap-d", root); mkdir_p(p);          /* no manifest -> skipped */
    snprintf(p, sizeof p, "%s/.hidden", root); mkdir_p(p);
    snprintf(p, sizeof p, "%s/snap-c.partial", root); mkdir_p(p);
    snprintf(p, sizeof p, "%s/snap-b/manifest.json", root);
    FILE *f = fopen(p, "wb");
    if (f) { fputs("{\"id\":\"snap-b\",\"file_count\":2,\"total_size\":30}", f); fclose(f); }
    /* corrupt manifest: the live fn falls back to {"id","file_count":0,"total_size":0} */
    snprintf(p, sizeof p, "%s/snap-a/manifest.json", root);
    f = fopen(p, "wb");
    if (f) { fputs("{not json", f); fclose(f); }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <limit>...\n", argv[0]); return 2; }
    make_fixture();
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_cli_backup_list_quick_snapshots");
        char *result = hermes_cli_backup_list_quick_snapshots((int)strtol(argv[i], NULL, 10));
        WCUP_VALSTR(result ? result : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_cli_backup_list_quick_snapshots");
    }
    return 0;
}
