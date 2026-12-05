/* gate: real_profile_copy_dir
 *
 * The stub returned "/tmp/hermes-profile-copy" for every browser on every platform -- a POSIX path
 * shape that does not exist on Windows, and the browser name was ignored entirely. The reference
 * returns <hermes home>/browser-profile/<browser>; the home prefix is an environment fact, so both
 * sides normalise it to <HOME>.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"

extern char *real_profile_copy_dir(const char *browser);
extern void hermes_get_home(char *buf, size_t sz);

static void home_norm(char *s)
{
    char home[1024];
    hermes_get_home(home, sizeof home);
    size_t hl = strlen(home);
    if (!hl) return;
    char *hit;
    while ((hit = strstr(s, home)) != NULL) {
        size_t tail = strlen(hit + hl);
        memmove(hit + 6, hit + hl, tail + 1);
        memcpy(hit, "<HOME>", 6);
    }
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s <browser>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("real_profile_copy_dir");
        char *r = real_profile_copy_dir(argv[i]);
        char line[2048];
        snprintf(line, sizeof line, "b=%s;dir=%s", argv[i], r ? r : "<none>");
        home_norm(line);
        if (getenv("WCUP_DEBUG")) fprintf(stderr, "LINE=%s\n", line);
        WCUP_VALSTR(line);
        free(r);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("real_profile_copy_dir");
    }
    return 0;
}
