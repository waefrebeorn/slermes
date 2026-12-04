/* gate: real__agent_model_metadata_py___strip_provider_prefix
 *
 * WIRED TO THE PORT (was a gap sentinel returning the function's name).
 * Port: src/agent/model_metadata.c::mm_strip_provider_prefix (rewritten).
 *
 * Python strips a COLON prefix, and only when the prefix is a REGISTERED provider
 * (get_provider_profile(prefix.strip().lower()) is not None) and the tail does not
 * match _OLLAMA_TAG_PATTERN. The old C body stripped at the first SLASH, so
 * "local:m" was untouched while "meta-llama/Llama-3" was truncated -- wrong in
 * both directions. Fixtures pin the colon rule, the provider test, the Ollama-tag
 * exception, the "http" escape and the unstripped return value.
 */
#include <stdio.h>
#include <stdlib.h>
#include "watercup.h"

extern const char *mm_strip_provider_prefix(const char *model);
extern void provider_profiles_register_builtin(void);

int main(int argc, char **argv) {
    if (argc < 3) {
        fputs("usage: harness _strip_provider_prefix <model>...", stderr);
        putchar(10);
        return 2;
    }
    provider_profiles_register_builtin();
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_strip_provider_prefix");
        const char *r = mm_strip_provider_prefix(argv[i]);
        WCUP_VALSTR(r ? r : "");
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s", cup);
        putchar(10);
        WCUP_END("_strip_provider_prefix");
    }
    return 0;
}
