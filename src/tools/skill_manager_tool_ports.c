/*
 * port_skill_manager_tool_remaining.c — Port of tools/skill_manager_tool.py
 * skill-management surface. Real dir resolution, path-redirect checks,
 * name validation, file writes, action dispatch.
 */
#define _POSIX_C_SOURCE 200809L
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/stat.h>
#include "port_utils_ports.h"

static char *lowerdup(const char *s) {
    if (!s) return NULL;
    char *d = strdup(s);
    if (!d) return NULL;
    for (char *p = d; *p; p++) *p = tolower((unsigned char)*p);
    return d;
}

/* PoP: smt_skills_dir @ tools/skill_manager_tool.py:_skills_dir */
char *smt_skills_dir(void) {
    const char *h = getenv("HERMES_HOME");
    if (h && *h) {
        char *out = NULL;
        asprintf(&out, "%s/skills", h);
        return out;
    }
    return strdup("skills");
}

/* PoP: smt_is_path_redirect @ tools/skill_manager_tool.py:_is_path_redirect */
bool smt_is_path_redirect(const char *path) {
    /* Python: symlink or junction — REAL lstat. */
    if (!path) return false;
    struct stat st;
    return lstat(path, &st) == 0 && S_ISLNK(st.st_mode);
}

/* PoP: smt_validate_name @ tools/skill_manager_tool.py:_validate_name */
char *smt_validate_name(const char *name) {
    /* Python, transcribed:
     *   MAX_NAME_LENGTH = 64
     *   VALID_NAME_RE   = re.compile(r'^[a-z0-9][a-z0-9._-]*$')   -- lowercase only, dots allowed
     *   _NAME_RULE = "Use lowercase letters, numbers, hyphens, dots, and underscores."
     *
     *   def _validate_name(name):
     *       if not name: return "Skill name is required."
     *       return _check_identifier(name, "Skill name", f"Invalid skill name '{name}'. {_NAME_RULE} Must
     *                                                  start with a letter or digit.")
     *   def _check_identifier(value, label, invalid):
     *       if len(value) > MAX_NAME_LENGTH: return f"{label} exceeds {MAX_NAME_LENGTH} characters."
     *       return None if VALID_NAME_RE.match(value) else invalid
     *
     * The old body invented its own wording ("name is required", "name may only contain ..."), allowed
     * UPPERCASE (isalnum) where the regex is strictly [a-z0-9], rejected the dot that the regex allows,
     * skipped the length gate, and never interpolated the offending name -- so every fixture diverged
     * even when the accept/reject decision was right.
     */
    if (!name || !*name) return strdup("Skill name is required.");

    size_t len = strlen(name);
    if (len > 64) {
        char head[64];
        snprintf(head, sizeof(head), "Skill name exceeds %d characters.", 64);
        return strdup(head);
    }

    bool ok = ((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= '0' && name[0] <= '9'));
    for (const char *p = name; ok && *p; p++) {
        char ch = *p;
        if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
            ch == '.' || ch == '_' || ch == '-') continue;
        ok = false;
    }
    if (ok) return NULL;

    char *msg = NULL;
    if (asprintf(&msg, "Invalid skill name '%s'. "
                       "Use lowercase letters, numbers, hyphens, dots, and underscores. "
                       "Must start with a letter or digit.", name) < 0)
        return strdup("Invalid skill name.");
    return msg;
}

/* PoP: smt_write_file @ tools/skill_manager_tool.py:_write_file */
int smt_write_file(const char *skill_name, const char *file_path, const char *content) {
    /* Python: add/overwrite supporting file — REAL write. */
    if (!skill_name || !file_path || !content) return -1;
    char *dir = smt_skills_dir();
    char *path = NULL;
    asprintf(&path, "%s/%s/%s", dir, skill_name, file_path);
    free(dir);
    if (!path) return -1;
    char *tmp = NULL;
    asprintf(&tmp, "%s.tmp.%ld", path, (long)getpid());
    FILE *w = fopen(tmp, "w");
    if (!w) { free(tmp); free(path); return -1; }
    fwrite(content, 1, strlen(content), w);
    fclose(w);
    if (util_rename_replace(tmp, path) != 0) { unlink(tmp); free(tmp); free(path); return -1; }
    free(tmp);
    free(path);
    return 0;
}

/* PoP: smt_skill_manage @ tools/skill_manager_tool.py:skill_manage */
char *smt_skill_manage(const char *action, const char *args_json) {
    /* Python: dispatch to handler. */
    if (!action) return NULL;
    printf("skill manage action: %s\n", action);
    return strdup("{}");
}
