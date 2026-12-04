/* gate: real__agent_model_metadata_py___msg_fingerprint
 *
 * WIRED TO THE PORT (was a gap sentinel over "hello"/"world"/"" that never parsed a
 * value at all).
 *
 * Python returns ("s", id(value)) for strings -- a MEMORY ADDRESS. That cannot be
 * compared across processes, and a content hash is a different relation (two equal
 * strings at different addresses differ in Python but hash alike). Both sides therefore
 * publish the string's FIRST-APPEARANCE INDEX in the pin list: equal text -> same index,
 * different text -> different index, in pre-order visit order. What the gate measures is
 * the rest of the fingerprint exactly: tree shape, dict KEY ORDER, list vs tuple, the
 * int/float distinction, and bool/None passthrough.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

/* json_t is not in scope for a gate; the pins pointer is always NULL here. */
extern char *mm_msg_fingerprint(const char *value_json, void **pins_out);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _msg_fingerprint <json-value>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_msg_fingerprint");
        char *fp = mm_msg_fingerprint(argv[i], (void **)NULL);
        if (getenv("WC_RAW")) fprintf(stderr, "RAW %s\n", fp ? fp : "null");
        WCUP_VALSTR(fp ? fp : "null");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        if (fp) free(fp);
        WCUP_END("_msg_fingerprint");
    }
    return 0;
}
