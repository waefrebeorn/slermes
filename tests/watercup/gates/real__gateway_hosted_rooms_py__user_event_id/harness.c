/* gate: real__gateway_hosted_rooms_py__user_event_id */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *user_event_id(const char *client_event_id);

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s user_event_id <input>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("user_event_id");
        const char *inp = argv[i];
        if (strcmp(inp, "NULL") == 0) inp = NULL;
        char *owned = user_event_id(inp);
        WCUP_VALSTR(owned ? owned : "");
        free(owned);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("user_event_id");
    }
    return 0;
}
