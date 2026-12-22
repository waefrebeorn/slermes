/* gate: real__utils_files_py__atomic_yaml_write_dump
 *
 * The DUMPER half of utils.atomic_yaml_write: Python hands it a dict and yaml.safe_dump
 * (sort_keys=False, default_flow_style=False) produces the bytes. The gate compares those
 * bytes exactly -- a dumper that quotes a key differently from safe_dump recreates the
 * read-side bug in reverse, so the cup is taken over the WHOLE text including newlines.
 *
 * Shapes covered: the context-length cache itself (model@url keys), quoting rules
 * ("x: y", "", "true", "123", "1.5", "#hash", "- dash", leading/trailing space),
 * INDENTLESS sequences under a key, 2-space nested mappings, {} and [].
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"
#include "slermes_json.h"

extern char *yaml_dump_json(const void *doc);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness atomic_yaml_write_dump <document-json>...", stderr);
        putchar(10);
        return 2;
    }
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("atomic_yaml_write_dump");
        json_t *doc = json_parse(argv[i], NULL);
        char *yaml = yaml_dump_json((const void *)doc);
        if (doc) json_free(doc);
        WCUP_VALSTR(yaml ? yaml : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        free(yaml);
        WCUP_END("atomic_yaml_write_dump");
    }
    return 0;
}
