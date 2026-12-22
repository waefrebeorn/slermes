/* gate: agent_credential_pool_py___normalize_pool_auth_type
 * Wired harness (was a traced copy rendering the port's
 * always-0 return code; the port prints its result).
 * Fixture {"provider","token","auth_type"}: packs the port's
 * tab-separated arg, captures stdout, renders trimmed.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "watercup.h"
#include "slermes_json.h"

extern int agent_credential_pool_u_normalize_pool_auth_type(const char *input);

static const char *fx_str(const json_t *fx, const char *key) {
    const json_t *v = fx ? json_obj_get(fx, key) : NULL;
    return (v && v->type == JSON_STRING) ? v->str_val : NULL;
}

static void run_one(const char *arg) {
    WCUP_BEGIN("agent_credential_pool_u_normalize_pool_auth_type");
    char *err = NULL;
    json_t *fx = json_parse(arg, &err);
    free(err);
    const char *provider = fx_str(fx, "provider");
    const char *token = fx_str(fx, "token");
    const char *auth_type = fx_str(fx, "auth_type");
    char packed[2048];
    snprintf(packed, sizeof(packed), "%s\t%s\t%s",
             provider ? provider : "", auth_type ? auth_type : "",
             token ? token : "");
    fflush(stdout);
    int sv = dup(1);
    FILE *cap = tmpfile();
    if (cap) dup2(fileno(cap), 1);
    agent_credential_pool_u_normalize_pool_auth_type(packed);
    fflush(stdout);
    char out[4096];
    out[0] = '\0';
    if (cap) {
        dup2(sv, 1); close(sv);
        fflush(cap);
        rewind(cap);
        size_t nr = fread(out, 1, sizeof(out) - 1, cap);
        out[nr] = '\0';
        fclose(cap);
    }
    size_t L = strlen(out);
    while (L && (out[L-1] == '\n' || out[L-1] == 13)) out[--L] = '\0';
    WCUP_VALSTR(out);
    char cup[32];
    WCUP_FINALIZE(cup, sizeof cup);
    printf("%s\n", cup);
    WCUP_END("agent_credential_pool_u_normalize_pool_auth_type");
    if (fx) json_free(fx);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s _normalize_pool_auth_type <fixture json>...\n", argv[0]); return 2; }
    for (int i = 2; i < argc; i++) run_one(argv[i]);
    return 0;
}
