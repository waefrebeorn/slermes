/* gate: port__tools_skills_hub_py___validate_skill_name
 * links the REAL port: src/skills_hub.c::hub_normalize_skill_name (Python: tools/skills_hub_models.py
 * _validate_skill_name -> _normalize_bundle_path(name, field_name="skill name", allow_nested=False)).
 *
 * WHAT WAS HERE BEFORE: sh45_validate_skill_name_json(fx) read "normalized"/"exc" OUT OF THE FIXTURE and
 * echoed them -- the fixture carried the expected answer, so the gate could only ever be "green". Its corpus
 * was {"name": .., "normalized": ..} JSON objects. Now the fixture is the raw name and both sides compute.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "watercup.h"

extern bool hub_normalize_skill_name(const char *name, char *out, size_t out_sz);

int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("validate_skill_name");
        char out[1024];
        bool ok = hub_normalize_skill_name(argv[i], out, sizeof out);
        char res[1100];
        if (ok) snprintf(res, sizeof res, "%s", out);
        else {
            /* Python message: "Unsafe skill name: empty path" for an empty/whitespace-only value,
             * "Unsafe skill name: <value>" for a rejected path. */
            const char *q = argv[i];
            while (*q == ' ' || *q == '\t' || *q == '\n' || *q == '\r') q++;
            if (!*q) snprintf(res, sizeof res, "exc:ValueError:Unsafe skill name: empty path");
            else snprintf(res, sizeof res, "exc:ValueError:Unsafe skill name: %s", argv[i]);
        }
        WCUP_VALSTR(res);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("validate_skill_name");
    }
    return 0;
}
