/* Gate-support exported port of tools/skills_hub_clawhub.py:_query_terms.
 * Python: re.split(r"[^a-z0-9]+", query.lower()) with empty terms dropped.
 * Returns a compact JSON array of tokens, e.g. ["hello","world"]. */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "slermes_json.h"

char *sh_query_terms_json(const char *s) {
    json_node_t *arr = json_new_array();
    if (s) {
        const char *p = s;
        while (*p) {
            while (*p && !((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                           (*p >= '0' && *p <= '9'))) p++;
            if (!*p) break;
            const char *start = p;
            while (*p && ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
                          (*p >= '0' && *p <= '9'))) p++;
            size_t len = (size_t)(p - start);
            char buf[1024];
            if (len >= sizeof buf) len = sizeof buf - 1;
            for (size_t i = 0; i < len; i++) buf[i] = (char)tolower((unsigned char)start[i]);
            buf[len] = '\0';
            json_array_append(arr, json_new_string(buf));
        }
    }
    char *r = json_serialize(arr);
    json_free(arr);
    return r ? r : strdup("[]");
}
