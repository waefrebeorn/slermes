/* gate: port__hermes_state_py__set_session_pinned — traced copy of hermes_state_set_session_pinned (scalar_multi) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include "watercup.h"
#include "hermes_state_db.h"

extern bool hermes_state_set_session_pinned(hermes_state_db_t *db, const char *session_id,
                        bool pinned);
extern hermes_state_db_t *hermes_state_db_open(const char *path);
extern void hermes_state_db_close(hermes_state_db_t *db);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s hermes_state_set_session_pinned <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("hermes_state_set_session_pinned");
    fflush(stdout);
    int _sv = dup(1);
    FILE *_dn = fopen("/dev/null", "w");
    if (_dn) dup2(fileno(_dn), 1);
    hermes_state_db_t *db = hermes_state_db_open(":memory:");
    bool result = false;
    if (db) {
        result = hermes_state_set_session_pinned(db, argv[2 + (i - 2 + 1) % 5],
                        (int)strtol(argv[2 + (i - 2 + 2) % 5], NULL, 10) != 0);
        hermes_state_db_close(db);
    }
    fflush(stdout);
    if (_dn) { dup2(_sv, 1); fclose(_dn); close(_sv); }
    WCUP_VALSTR(result ? "true" : "false");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("hermes_state_set_session_pinned");
    }
    return 0;
}
