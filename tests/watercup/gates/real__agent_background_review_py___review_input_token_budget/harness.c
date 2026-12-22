/* gate: _review_input_token_budget
 * Wired harness: calls review_input_token_budget
 * (background_review_ports.c). The previous harness echoed
 * the fixture expected field. task_cfg / context_length are
 * materialized from the fixture like the strengthened twin
 * (absent task_cfg -> NULL, i.e. the temp-home config arm
 * with an empty config; only a genuine integral JSON number
 * context_length counts, mirroring Python isinstance(int)
 * excluding bool/float). Temp home cleaned up on exit.
 */
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "watercup.h"
#include "slermes_json.h"
extern int *review_input_token_budget(const json_t *task_cfg, long context_length, int has_context);

static int home_ready = 0;
static char home_dir[1024];

static void ensure_home(void) {
    if (home_ready) return;
    home_ready = 1;
    const char *td = getenv("TMPDIR");
    if (!td || !*td) td = getenv("TEMP");
    if (!td || !*td) td = ".";
    snprintf(home_dir, sizeof(home_dir), "%s/slermes_ritbXXXXXX", td);
    if (!mkdtemp(home_dir)) snprintf(home_dir, sizeof(home_dir), "%s", td);
    setenv("SLERMES_HOME", home_dir, 1);
    unsetenv("HERMES_HOME");
    char path[1200];
    snprintf(path, sizeof(path), "%s/config.yaml", home_dir);
    FILE *f = fopen(path, "wb");
    if (f) { fputs("{}", f); fclose(f); }
}
int main(int argc, char **argv) {
    if (argc < 3) return 2;
    for (int i = 2; i < argc; i++) {
        WCUP_BEGIN("_review_input_token_budget");
        char *err = NULL;
        json_t *fx = json_parse(argv[i], &err);
        ensure_home();
        json_t *tv = fx ? json_obj_get(fx, "task_cfg") : NULL;
        const json_t *task_cfg = (tv && tv->type != JSON_NULL) ? tv : NULL;
        json_t *cv = fx ? json_obj_get(fx, "context_length") : NULL;
        long ctx = 0;
        int has_ctx = 0;
        if (cv && cv->type == JSON_NUMBER && cv->num_val == (double)(long long)cv->num_val) {
            ctx = (long)cv->num_val;
            has_ctx = 1;
        }
        int *res = review_input_token_budget(task_cfg, ctx, has_ctx);
        char buf[64];
        if (res) snprintf(buf, sizeof(buf), "%d", *res);
        else snprintf(buf, sizeof(buf), "None");
        WCUP_VALSTR(buf);
        free(res);
        if (fx) json_free(fx);
        free(err);
        char cup[32];
        WCUP_FINALIZE(cup, sizeof cup);
        printf("%s\n", cup);
        WCUP_END("_review_input_token_budget");
    }
    if (home_ready) {
        char path[1200];
        snprintf(path, sizeof(path), "%s/config.yaml", home_dir);
        remove(path);
        rmdir(home_dir);
    }
    return 0;
}
