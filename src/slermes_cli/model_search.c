/*
 * model_search.c — canonical C11 port of slermes_cli/model_search.py.
 */

#include "slermes_json.h"
#include "slermes_logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* === dissolved from ports_wrappers.c === */
/* PoP: slermes_cli_model_search_model_alias_canonical @ slermes_cli/model_search.py:model_alias_canonical */
int slermes_cli_model_search_model_alias_canonical(const char *arg) {
    /* Python: return canonical slug for a bare wire-id alias.
     * Arg = model id. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: slermes_cli_model_search_model_search_text @ slermes_cli/model_search.py:model_search_text */
int slermes_cli_model_search_model_search_text(const char *arg) {
    /* Python: return haystack for fuzzy model search.
     * Arg = model id. */
    if (!arg || !*arg) { printf("\n"); return 0; }
    printf("%s\n", arg);
    return 0;
}

/* PoP: ms_alias_canonical_json @ slermes_cli/model_search.py:model_alias_canonical */
/* fx = {"model": str|null} */
char *ms_alias_canonical_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model") : NULL;
    const char *model = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    char key[512];
    size_t pos = 0;
    const char *q = model;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    for (; *q && pos + 1 < sizeof(key); q++) {
        unsigned char c = (unsigned char)*q;
        key[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    while (pos > 0 && (key[pos-1] == ' ' || key[pos-1] == '\t' ||
                        key[pos-1] == '\n' || key[pos-1] == '\r')) pos--;
    key[pos] = '\0';
    if (strcmp(key, "k3") == 0) return strdup("kimi-k3");
    if (strcmp(key, "x-preview-f-free") == 0) return strdup("ox-alpha");
    return strdup(key);
}

/* PoP: ms_search_text_json @ slermes_cli/model_search.py:model_search_text */
/* fx = {"model": str|null} */
char *ms_search_text_json(const json_t *fx) {
    const json_t *mv = fx && fx->type == JSON_OBJECT ? json_obj_get(fx, "model") : NULL;
    const char *model = (mv && mv->type == JSON_STRING && mv->str_val) ? mv->str_val : "";
    const char *q = model;
    while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
    size_t len = strlen(q);
    while (len > 0 && (q[len-1] == ' ' || q[len-1] == '\t' ||
                        q[len-1] == '\n' || q[len-1] == '\r')) len--;
    if (len == 0) return strdup(model);
    char mid[512];
    if (len >= sizeof(mid)) len = sizeof(mid) - 1;
    memcpy(mid, q, len);
    mid[len] = '\0';
    char low[512];
    size_t pos = 0;
    for (size_t i = 0; i < len && pos + 1 < sizeof(low); i++) {
        unsigned char c = (unsigned char)mid[i];
        low[pos++] = (char)((c >= 'A' && c <= 'Z') ? c + 32 : c);
    }
    low[pos] = '\0';
    const char *aliases = NULL;
    if (strcmp(low, "k3") == 0) aliases = "kimi-k3 kimi";
    else if (strcmp(low, "x-preview-f-free") == 0) aliases = "ox-alpha ox";
    char *out = NULL;
    if (aliases) asprintf(&out, "%s %s", mid, aliases);
    else out = strdup(mid);
    return out;
}
