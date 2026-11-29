#include "hermes_json.h"
#include <stdio.h>
#include <stdlib.h>
#include "noc_cn_1495dc4c38.h"
int main(void) {
    /* getline, not a fixed buffer: the longest fixture line is 7,547 bytes in an 8,192-byte buffer, so one case
     * growing by 8% would be split and silently dropped. */
    char *line = NULL;
    size_t cap = 0;
    setvbuf(stdout, NULL, _IOFBF, 1u << 20);
    while (getline(&line, &cap, stdin) != -1) {
        if (!strchr(line, '{')) continue;
        json_t *in = json_parse(line, NULL);
        if (!in) continue;
        json_t *out = cn_1495dc4c38_constants();
        char *s = json_dumps(out, 0);
        printf("{\"func\":\"constants\",\"out\":%s}\n", s ? s : "null");
        free(s); json_free(out); json_free(in);
    }
    free(line);
    return 0;
}
