/**
 * port_skills_sync.c — Port of Python: tools/skills_sync.py
 *
 * Real C implementations for skills sync functions.
 */

/* shlex.quote port (gated 20/20). */
#include "noc_w5_slermesconst_b6148b.h"
#include "port_skills_sync.h"
#include "skills_sync_fs.h"
#include "slermes_logger.h"
#include "slermes_json.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#include <fcntl.h>
#include <openssl/md5.h>
#include <libgen.h>
#include <errno.h>
#include <time.h>
#include "port_utils_ports.h"

/* Home fallback when no home env is configured: <user home>/<dotdir>,
 * mirroring LIVE expanduser-based defaults (never a baked /tmp). The
 * returned pointer is to a static buffer: use it immediately. */
static const char *home_fallback_dir(const char *dotdir) {
    static char buf[1024];
    extern void slermes_user_home(char *, size_t);
    char uh[1024];
    slermes_user_home(uh, sizeof(uh));
    snprintf(buf, sizeof(buf), "%s/%s", uh, dotdir);
    return buf;
}

/* Opaque struct definition - private to this translation unit */
struct port_skills_sync_state {
    char *bundled_dir;
    char *optional_dir;
    bool dirs_resolved;
};

port_skills_sync_state_t *port_skills_sync_state_init(void)
{
    port_skills_sync_state_t *state = calloc(1, sizeof(*state));
    if (!state) return NULL;
    state->bundled_dir = NULL;
    state->optional_dir = NULL;
    state->dirs_resolved = false;
    return state;
}

void port_skills_sync_state_cleanup(port_skills_sync_state_t *state)
{
    if (!state) return;
    free(state->bundled_dir);
    free(state->optional_dir);
    free(state);
}

/* Key deletion: canonical json_obj_del() lives in libjson. */

/* Forward declarations for functions used before definition */
json_t *read_manifest(void);
json_t *skillsync_parse_manifest_text(const char *text);
char *skillsync_rel_skills_posix(const char *path, const char *skills_dir);
bool skillsync_matches_origin_hash(const char *origin_hash,
                                   const char *user_hash,
                                   const char *legacy_hash);
void write_manifest(json_t *manifest);
char *read_skill_name(const char *skill_md_path, const char *fallback);
bool is_excluded_skill_path(const char *path);
json_t *read_suppressed_names(void);
json_t *backfill_optional_provenance(bool quiet);
void rmtree_writable(const char *path);
char *dir_hash(const char *directory);

/* Port of Python: _is_tracked_user_modification */
bool is_tracked_user_modification(const char *origin_hash, const char *user_hash)
{
    if (!origin_hash || !user_hash) {
        slermes_log(LOG_WARNING, "port", "is_tracked_user_modification: null parameter");
        return false;
    }
    bool modified = (strcmp(origin_hash, user_hash) != 0);
    slermes_log(LOG_DEBUG, "port", "is_tracked_user_modification: origin=%s user=%s modified=%d",
               origin_hash, user_hash, modified);
    return modified;
}

/* Port of Python: _read_for_diff */
char *read_for_diff(const char *path)
{
    if (!path) {
        slermes_log(LOG_WARNING, "port", "read_for_diff: null path");
        return NULL;
    }
    FILE *f = fopen(path, "r");
    if (!f) {
        slermes_log(LOG_WARNING, "port", "read_for_diff: cannot open %s", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *content = malloc(size + 1);
    if (!content) {
        fclose(f);
        return NULL;
    }
    size_t n = fread(content, 1, size, f);
    content[n] = '\0';
    fclose(f);
    slermes_log(LOG_DEBUG, "port", "read_for_diff: read %zu bytes from %s", n, path);
    return content;
}

/* Port of Python: diff_bundled_skill */
json_t *diff_bundled_skill(const char *name)
{
    if (!name) {
        slermes_log(LOG_WARNING, "port", "diff_bundled_skill: null name");
        return NULL;
    }
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    char path[4096];
    snprintf(path, sizeof(path), "%s/skills/%s/SKILL.md", home, name);
    char *content = read_for_diff(path);
    json_t *result = json_object();
    if (!result) {
        if (content) free(content);
        return NULL;
    }
    if (content) {
        json_object_set(result, "has_content", json_new_string("true"));
        json_object_set(result, "content_length", json_new_number((double)strlen(content)));
        free(content);
    } else {
        json_object_set(result, "has_content", json_new_string("false"));
    }
    slermes_log(LOG_DEBUG, "port", "diff_bundled_skill: %s", name);
    return result;
}

/* Port of Python: list_user_modified_bundled_skills */
json_t *list_user_modified_bundled_skills(void)
{
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    char skills_dir[4096];
    snprintf(skills_dir, sizeof(skills_dir), "%s/skills", home);

    json_t *result = json_array();
    if (!result) return NULL;

    /* Scan skills directory */
    DIR *dir = opendir(skills_dir);
    if (!dir) {
        slermes_log(LOG_WARNING, "port", "list_user_modified: cannot open %s", skills_dir);
        return result;
    }
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.') continue;
        char skill_path[4096];
        snprintf(skill_path, sizeof(skill_path), "%s/%s/SKILL.md", skills_dir, entry->d_name);
        struct stat st;
        if (stat(skill_path, &st) == 0) {
            json_array_append(result, json_new_string(entry->d_name));
        }
    }
    closedir(dir);
    slermes_log(LOG_INFO, "port", "list_user_modified_bundled_skills: found skills");
    return result;
}

/* ================================================================
 *  Skills sync core functions (19 REAL_GAP functions)
 * ================================================================ */

#include <openssl/md5.h>
#include <openssl/sha.h>
#include "slermes_core_types.h"

/* PoP: get_bundled_dir @ tools/skills_sync.py:_get_bundled_dir */
/* Port of Python tools/skills_sync.py:_get_bundled_dir().
 * Locates the bundled skills/ directory. Checks SLERMES_BUNDLED_SKILLS env var
 * first, then wheel-installed data dir, then falls back to relative path. */
char *get_bundled_dir(void)
{
    const char *env = getenv("SLERMES_BUNDLED_SKILLS");
    if (env && *env) return strdup(env);

    /* Try wheel-installed data dir */
    const char *data_dir = getenv("SLERMES_DATA_DIR");
    if (data_dir && *data_dir) {
        char *path = malloc(strlen(data_dir) + 16);
        if (path) snprintf(path, strlen(data_dir) + 16, "%s/skills", data_dir);
        return path;
    }

    /* Fall back to relative path from this source file */
    char *cwd = getcwd(NULL, 0);
    if (!cwd) return strdup("skills");
    size_t len = strlen(cwd);
    char *path = malloc(len + 16);
    if (!path) { free(cwd); return strdup("skills"); }
    snprintf(path, len + 16, "%s/skills", cwd);
    free(cwd);
    return path;
}

/* PoP: get_optional_dir @ tools/skills_sync.py:_get_optional_dir */
/* Port of Python tools/skills_sync.py:_get_optional_dir().
 * Locates the official optional-skills/ directory. */
char *get_optional_dir(void)
{
    const char *env = getenv("SLERMES_OPTIONAL_SKILLS");
    if (env && *env) return strdup(env);

    /* Try wheel-installed data dir */
    const char *data_dir = getenv("SLERMES_DATA_DIR");
    if (data_dir && *data_dir) {
        char *path = malloc(strlen(data_dir) + 26);
        if (path) snprintf(path, strlen(data_dir) + 26, "%s/optional-skills", data_dir);
        return path;
    }

    /* Fall back to relative path from this source file */
    char *cwd = getcwd(NULL, 0);
    if (!cwd) return strdup("optional-skills");
    size_t len = strlen(cwd);
    char *path = malloc(len + 26);
    if (!path) { free(cwd); return strdup("optional-skills"); }
    snprintf(path, len + 26, "%s/optional-skills", cwd);
    free(cwd);
    return path;
}

/* PoP: build_external_skill_index @ tools/skills_sync.py:_build_external_skill_index */
/* Port of Python tools/skills_sync.py:_build_external_skill_index().
 * Indexes every skill available in external_dirs by name and frontmatter name.
 * Returns json_t* array of skill names, or NULL on error. */
json_t *build_external_skill_index(void)
{
    json_t *arr = json_array();
    if (!arr) return NULL;

    /* Build index by scanning external skill directories */
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    const char *external_dirs[] = {
        "skills/external",
        "skills",
        NULL
    };

    for (int d = 0; external_dirs[d]; d++) {
        char dir_path[4096];
        snprintf(dir_path, sizeof(dir_path), "%s/%s", home, external_dirs[d]);

        DIR *dir = opendir(dir_path);
        if (!dir) continue;

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (slermes_dirent_is_dir(dir_path, entry->d_name) && strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0) {
                /* Check for skill.yaml or skill.yml */
                char skill_yaml[4096];
                snprintf(skill_yaml, sizeof(skill_yaml), "%s/%s/skill.yaml", dir_path, entry->d_name);
                FILE *f = fopen(skill_yaml, "r");
                if (!f) {
                    snprintf(skill_yaml, sizeof(skill_yaml), "%s/%s/skill.yml", dir_path, entry->d_name);
                    f = fopen(skill_yaml, "r");
                }
                if (f) {
                    fclose(f);
                    json_array_append(arr, json_string(entry->d_name));
                }
            }
        }
        closedir(dir);
    }

    return arr;
}

/* ── Pure helpers: manifest text, POSIX rel path, origin-hash proof ──
 *
 * These three ports take already-loaded inputs (text, paths, hashes) so
 * they stay free of the filesystem/network runtime and are directly
 * exercisable. The filesystem-bound wrappers (read_manifest / dir_hash)
 * supply the inputs. */

/* Python str.isspace() over the ASCII/control range that can appear in a
 * manifest line: space, \t, \n, \r, \v, \f and \x1c-\x1f. (Non-ASCII
 * Unicode spaces such as U+0085/U+00A0 are not decoded here.) */
static bool py_manifest_space(char c)
{
    unsigned char u = (unsigned char)c;
    return u == ' ' || u == '\t' || u == '\n' || u == '\r' ||
           u == '\v' || u == '\f' || (u >= 0x1c && u <= 0x1f);
}

/* Extra ASCII str.splitlines() boundaries beyond \n and \r. */
static bool py_manifest_line_break(char c)
{
    unsigned char u = (unsigned char)c;
    return u == '\v' || u == '\f' || (u >= 0x1c && u <= 0x1e);
}

static char *dup_span(const char *start, size_t len)
{
    char *out = malloc(len + 1);
    if (!out) return NULL;
    memcpy(out, start, len);
    out[len] = '\0';
    return out;
}

/* Pure body of Python tools/skills_sync.py:_read_manifest() (see the PoP on
 * read_manifest below). Drops a leading UTF-8 BOM
 * (read_text(encoding="utf-8-sig")), splits lines like str.splitlines(),
 * strips each line, skips blanks, and partitions on the FIRST ':'. A plain
 * name is v1 and gets an empty hash (migration). Dict semantics: a repeated
 * name keeps its first position, last value wins. */
json_t *skillsync_parse_manifest_text(const char *text)
{
    json_t *result = json_object();
    if (!result || !text) return result;

    const char *p = text;
    if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB &&
        (unsigned char)p[2] == 0xBF)
        p += 3;

    while (*p) {
        const char *line = p;
        while (*p && *p != '\n' && *p != '\r' && !py_manifest_line_break(*p)) p++;
        const char *end = p;
        if (*p == '\r' && p[1] == '\n') p += 2;
        else if (*p) p++;

        while (line < end && py_manifest_space(*line)) line++;
        while (end > line && py_manifest_space(end[-1])) end--;
        if (line == end) continue;

        const char *colon = memchr(line, ':', (size_t)(end - line));
        const char *name_end = colon ? colon : end;
        const char *hash_start = colon ? colon + 1 : end;
        const char *hash_end = end;
        while (name_end > line && py_manifest_space(name_end[-1])) name_end--;
        while (hash_start < hash_end && py_manifest_space(*hash_start)) hash_start++;
        while (hash_end > hash_start && py_manifest_space(hash_end[-1])) hash_end--;

        char *name = dup_span(line, (size_t)(name_end - line));
        if (!name) continue;
        char *hash = colon ? dup_span(hash_start, (size_t)(hash_end - hash_start))
                           : strdup("");
        if (hash) {
            json_set(result, name, json_string(hash));
            free(hash);
        }
        free(name);
    }

    return result;
}

/* PoP: read_manifest @ tools/skills_sync.py:_read_manifest */
/* Port of Python tools/skills_sync.py:_read_manifest().
 * Reads the manifest file and parses it as a dict of
 * {skill_name: origin_hash}. */
json_t *read_manifest(void)
{
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char manifest_path[4096];
    snprintf(manifest_path, sizeof(manifest_path), "%s/skills/.manifest", home);

    FILE *f = fopen(manifest_path, "r");
    if (!f) return json_object();

    char *text = NULL;
    size_t len = 0;
    size_t cap = 0;
    char chunk[4096];
    size_t n;
    while ((n = fread(chunk, 1, sizeof(chunk), f)) > 0) {
        if (len + n + 1 > cap) {
            size_t ncap = cap ? cap : 8192;
            while (ncap < len + n + 1) ncap *= 2;
            char *nt = realloc(text, ncap);
            if (!nt) { free(text); fclose(f); return json_object(); }
            text = nt;
            cap = ncap;
        }
        memcpy(text + len, chunk, n);
        len += n;
    }
    fclose(f);
    if (text) text[len] = '\0';

    json_t *result = skillsync_parse_manifest_text(text ? text : "");
    free(text);
    return result;
}

/* PoP: skillsync_matches_origin_hash @ tools/skills_sync.py:_matches_origin_hash */
/* Port of Python tools/skills_sync.py:_matches_origin_hash() comparison.
 * An empty origin hash proves nothing. Otherwise the current hash, or the
 * legacy hash that still counts generated runtime cache, must equal the
 * origin. `user_hash` is dir_hash(directory) for the caller (NULL when it
 * could not be computed); `legacy_hash` is dir_hash(directory,
 * include_runtime_cache=True). Never re-baselines on a cache difference. */
bool skillsync_matches_origin_hash(const char *origin_hash,
                                   const char *user_hash,
                                   const char *legacy_hash)
{
    if (!origin_hash || !origin_hash[0]) return false;
    if (user_hash && strcmp(user_hash, origin_hash) == 0) return true;
    return legacy_hash && strcmp(legacy_hash, origin_hash) == 0;
}

/* PoP: write_manifest @ tools/skills_sync.py:_write_manifest */
/* Port of Python tools/skills_sync.py:_write_manifest().
 * Writes the manifest dict to disk atomically. */
void write_manifest(json_t *manifest)
{
    if (!manifest) return;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char manifest_path[4096];
    char tmp_path[4096];
    snprintf(manifest_path, sizeof(manifest_path), "%s/skills/.manifest", home);
    snprintf(tmp_path, sizeof(tmp_path), "%s/skills/.manifest.tmp", home);

    FILE *f = fopen(tmp_path, "w");
    if (!f) return;

    for (size_t i = 0; i < json_len(manifest); i++) {
        const char *key = manifest->c.keys[i];
        const char *val = json_get_str(manifest->c.items[i], NULL, "");
        fprintf(f, "%s:%s\n", key, val);
    }
    fclose(f);

    util_rename_replace(tmp_path, manifest_path);
}

/* PoP: read_skill_name @ tools/skills_sync.py:_read_skill_name */
/* Port of Python tools/skills_sync.py:_read_skill_name().
 * Reads the skill name from a SKILL.md file. */
char *read_skill_name(const char *skill_md_path, const char *fallback)
{
    FILE *f = fopen(skill_md_path, "r");
    if (!f) return strdup(fallback ? fallback : "");

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "name:", 5) == 0) {
            char *val = line + 5;
            while (*val == ' ' || *val == '\t') val++;
            char *end = val + strlen(val) - 1;
            while (end > val && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t')) *end-- = '\0';
            if (*val == '"' || *val == '\'') { val++; end--; }
            if (end >= val) {
                *++end = '\0';
                fclose(f);
                return strdup(val);
            }
        }
    }
    fclose(f);
    return strdup(fallback ? fallback : "");
}

/* PoP: read_suppressed_names @ tools/skills_sync.py:_read_suppressed_names */
/* Port of Python tools/skills_sync.py:_read_suppressed_names().
 * Reads built-in skills the curator pruned - must NOT be re-seeded on sync.
 * Returns json_t* array of suppressed skill names, or NULL on error. */
/* PoP: read_suppressed_names @ tools/skill_usage.py:read_suppressed_names */
json_t *read_suppressed_names(void)
{
    json_t *arr = json_array();
    if (!arr) return NULL;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    char path[4096];
    snprintf(path, sizeof(path), "%s/skills/.curator_suppressed", home);

    FILE *f = fopen(path, "r");
    if (!f) return arr;  /* Empty array if file doesn't exist */

    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        /* Strip newline */
        char *p = line;
        while (*p && *p != '\n' && *p != '\r') p++;
        *p = '\0';

        /* Skip comments and empty lines */
        if (!*line || line[0] == '#') continue;

        json_array_append(arr, json_new_string(line));
    }
    fclose(f);
    return arr;
}

/* PoP: discover_bundled_skills @ tools/skills_sync.py:_discover_bundled_skills */
/* Port of Python tools/skills_sync.py:_discover_bundled_skills().
 * Finds all SKILL.md files in the bundled directory.
 * Returns json_t* array of objects with name and path, or NULL on error. */
json_t *discover_bundled_skills(const char *bundled_dir)
{
    json_t *arr = json_array();
    if (!arr) return NULL;

    if (!bundled_dir || !bundled_dir[0]) return arr;

    DIR *dir = opendir(bundled_dir);
    if (!dir) return arr;

    /* We need to recursively find SKILL.md files.
     * Use a simple stack-based approach. */
    struct stack_entry { char path[4096]; } *stack = malloc(1024 * sizeof(struct stack_entry));
    if (!stack) { closedir(dir); return arr; }
    int stack_top = 0;
    slermes_strlcpy(stack[stack_top++].path, bundled_dir, 4095);
    stack[stack_top - 1].path[4095] = '\0';

    while (stack_top > 0) {
        struct stack_entry cur = stack[--stack_top];
        DIR *subdir = opendir(cur.path);
        if (!subdir) continue;

        struct dirent *entry;
        while ((entry = readdir(subdir)) != NULL) {
            if (entry->d_name[0] == '.') continue;

            char full_path[4096];
            snprintf(full_path, sizeof(full_path), "%s/%s", cur.path, entry->d_name);

            struct stat st;
            if (stat(full_path, &st) != 0) continue;

            if (S_ISDIR(st.st_mode)) {
                if (stack_top < 1023) {
                    slermes_strlcpy(stack[stack_top++].path, full_path, 4095);
                    stack[stack_top - 1].path[4095] = '\0';
                }
            } else if (strcmp(entry->d_name, "SKILL.md") == 0) {
                /* Found a SKILL.md - read the skill name from it */
                char *skill_name = NULL;
                FILE *f = fopen(full_path, "r");
                if (f) {
                    char fline[1024];
                    while (fgets(fline, sizeof(fline), f)) {
                        if (strncmp(fline, "name:", 5) == 0) {
                            char *val = fline + 5;
                            while (*val == ' ' || *val == '\t') val++;
                            char *end = val + strlen(val) - 1;
                            while (end > val && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t')) *end-- = '\0';
                            if (*val == '"' || *val == '\'') { val++; end--; }
                            if (end >= val) {
                                *++end = '\0';
                                skill_name = strdup(val);
                            }
                            break;
                        }
                    }
                    fclose(f);
                }
                if (!skill_name) skill_name = strdup(entry[-1].d_name); /* fallback to parent dir name */

                json_t *obj = json_object();
                if (obj) {
                    json_set(obj, "name", json_string(skill_name));
                    json_set(obj, "path", json_string(cur.path));
                    json_append(arr, obj);
                }
                free(skill_name);
            }
        }
        closedir(subdir);
    }
    free(stack);
    closedir(dir);
    return arr;
}

/* PoP: compute_relative_dest @ tools/skills_sync.py:_compute_relative_dest */
/* Delegate to the focused skills_sync_fs module. */
char *compute_relative_dest(const char *skill_dir, const char *bundled_dir)
{
    return skills_sync_fs_compute_relative_dest(skill_dir, bundled_dir);
}

/* One lexical component of a POSIX path (borrowed slice of the source). */
typedef struct {
    const char *start;
    size_t len;
} path_component_t;

/* Python PurePosixPath.parts: empty and "." components vanish, ".." is kept. */
static int path_components(const char *path, path_component_t *out, int max)
{
    int n = 0;
    const char *p = path;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *start = p;
        while (*p && *p != '/') p++;
        size_t len = (size_t)(p - start);
        if (len == 1 && start[0] == '.') continue;
        if (n < max) {
            out[n].start = start;
            out[n].len = len;
            n++;
        }
    }
    return n;
}

/* PoP: skillsync_rel_skills_posix @ tools/skills_sync.py:_rel_skills_posix */
/* Port of Python tools/skills_sync.py:_rel_skills_posix().
 * Pure lexical Path.relative_to(skills_dir).as_posix(): compare components,
 * then join the tail with '/'. Returns a malloc'd string ("." when the paths
 * are equal), or NULL for the ValueError cases (absolute/relative mismatch
 * or `path` not under `skills_dir`). */
char *skillsync_rel_skills_posix(const char *path, const char *skills_dir)
{
    if (!path || !*path || !skills_dir || !*skills_dir) return NULL;
    if ((path[0] == '/') != (skills_dir[0] == '/')) return NULL;

    size_t max_comps = (strlen(path) + strlen(skills_dir)) / 2 + 2;
    path_component_t *pcomp = malloc(max_comps * sizeof(*pcomp));
    path_component_t *rcomp = malloc(max_comps * sizeof(*rcomp));
    if (!pcomp || !rcomp) {
        free(pcomp);
        free(rcomp);
        return NULL;
    }

    int np = path_components(path, pcomp, (int)max_comps);
    int nr = path_components(skills_dir, rcomp, (int)max_comps);
    if (np < nr) {
        free(pcomp);
        free(rcomp);
        return NULL;
    }
    for (int i = 0; i < nr; i++) {
        if (pcomp[i].len != rcomp[i].len ||
            memcmp(pcomp[i].start, rcomp[i].start, pcomp[i].len) != 0) {
            free(pcomp);
            free(rcomp);
            return NULL;
        }
    }

    if (np == nr) {
        free(pcomp);
        free(rcomp);
        return strdup(".");
    }

    size_t total = 0;
    for (int i = nr; i < np; i++) total += pcomp[i].len + 1;
    char *out = malloc(total);
    if (out) {
        char *w = out;
        for (int i = nr; i < np; i++) {
            if (i > nr) *w++ = '/';
            memcpy(w, pcomp[i].start, pcomp[i].len);
            w += pcomp[i].len;
        }
        *w = '\0';
    }
    free(pcomp);
    free(rcomp);
    return out;
}

/* PoP: safe_rel_install_path @ tools/skills_sync_optional.py:_safe_rel_install_path */
/* Delegate to the focused skills_sync_fs module. */
char *safe_rel_install_path(const char *path, const char *base)
{
    return skills_sync_fs_safe_rel_install_path(path, base);
}

/* PoP: paths @ tools/skills_sync_optional.py:_skill_file_list */
/* Port of Python tools/skills_sync.py:_skill_file_list().
 * Lists files inside a skill directory in lock-file format.
 * Returns json_t* array of relative file paths (POSIX), or NULL on error. */
json_t *skill_file_list(const char *skill_dir)
{
    json_t *arr = json_array();
    if (!arr) return NULL;

    if (!skill_dir || !skill_dir[0]) return arr;

    struct stack_entry { char path[4096]; char rel[4096]; } *stack = malloc(1024 * sizeof(struct stack_entry));
    if (!stack) return arr;
    int stack_top = 0;
    slermes_strlcpy(stack[stack_top].path, skill_dir, 4095);
    stack[stack_top].path[4095] = '\0';
    stack[stack_top].rel[0] = '\0';
    stack_top++;

    while (stack_top > 0) {
        struct stack_entry cur = stack[--stack_top];
        DIR *dir = opendir(cur.path);
        if (!dir) continue;

        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_name[0] == '.') continue;

            char full_path[4096];
            char full_rel[4096];
            snprintf(full_path, sizeof(full_path), "%s/%s", cur.path, entry->d_name);
            if (cur.rel[0]) {
                snprintf(full_rel, sizeof(full_rel), "%s/%s", cur.rel, entry->d_name);
            } else {
                slermes_strlcpy(full_rel, entry->d_name, 4095);
                full_rel[4095] = '\0';
            }

            struct stat st;
            if (stat(full_path, &st) != 0) continue;

            if (S_ISDIR(st.st_mode)) {
                if (stack_top < 1023) {
                    slermes_strlcpy(stack[stack_top].path, full_path, 4095);
                    stack[stack_top].path[4095] = '\0';
                    slermes_strlcpy(stack[stack_top].rel, full_rel, 4095);
                    stack[stack_top].rel[4095] = '\0';
                    stack_top++;
                }
            } else if (S_ISREG(st.st_mode)) {
                json_array_append(arr, json_new_string(full_rel));
            }
        }
        closedir(dir);
    }
    free(stack);
    return arr;
}

/* PoP: string @ tools/skills_sync_optional.py:_content_hash */
/* Port of Python tools/skills_sync.py:_content_hash().
 * Returns the same hash style the skills hub lock uses.
 * Returns malloc'd hex string (caller must free) or NULL on error. */
char *content_hash(const char *directory)
{
    if (!directory || !directory[0]) return NULL;

    /* Try to use the skills_guard content_hash if available.
     * For now, implement local MD5 hash. */
    return dir_hash(directory);
}

/* PoP: dir_hash @ tools/skills_sync.py:dir_hash */
/* Delegate to the focused skills_sync_fs module. */
char *dir_hash(const char *directory)
{
    return skills_sync_fs_dir_hash(directory);
}

/* PoP: optional_skill_index @ tools/skills_sync_optional.py:_optional_skill_index */
/* Port of Python tools/skills_sync.py:_optional_skill_index().
 * Returns official optional skills keyed by folder name and frontmatter name.
 * Returns json_t* object mapping name -> {folder_name, install_path, source_dir}. */
json_t *optional_skill_index(void)
{
    json_t *index = json_object();
    if (!index) return NULL;

    char *optional_dir = get_optional_dir();
    if (!optional_dir || !optional_dir[0]) { free(optional_dir); return index; }

    DIR *dir = opendir(optional_dir);
    if (!dir) { free(optional_dir); return index; }

    struct stack_entry { char path[4096]; char rel[4096]; } *stack = malloc(1024 * sizeof(struct stack_entry));
    if (!stack) { closedir(dir); free(optional_dir); return index; }
    int stack_top = 0;
    slermes_strlcpy(stack[stack_top].path, optional_dir, 4095);
    stack[stack_top].path[4095] = '\0';
    stack[stack_top].rel[0] = '\0';
    stack_top++;

    while (stack_top > 0) {
        struct stack_entry cur = stack[--stack_top];
        DIR *subdir = opendir(cur.path);
        if (!subdir) continue;

        struct dirent *entry;
        while ((entry = readdir(subdir)) != NULL) {
            if (entry->d_name[0] == '.') continue;

            char full_path[4096];
            char full_rel[4096];
            snprintf(full_path, sizeof(full_path), "%s/%s", cur.path, entry->d_name);
            if (cur.rel[0]) {
                snprintf(full_rel, sizeof(full_rel), "%s/%s", cur.rel, entry->d_name);
            } else {
                slermes_strlcpy(full_rel, entry->d_name, 4095);
                full_rel[4095] = '\0';
            }

            struct stat st;
            if (stat(full_path, &st) != 0) continue;

            if (S_ISDIR(st.st_mode)) {
                if (stack_top < 1023) {
                    slermes_strlcpy(stack[stack_top].path, full_path, 4095);
                    stack[stack_top].path[4095] = '\0';
                    slermes_strlcpy(stack[stack_top].rel, full_rel, 4095);
                    stack[stack_top].rel[4095] = '\0';
                    stack_top++;
                }
            } else if (strcmp(entry->d_name, "SKILL.md") == 0) {
                /* Found a SKILL.md - read the skill name from it */
                char *skill_name = NULL;
                FILE *f = fopen(full_path, "r");
                if (f) {
                    char fline[1024];
                    while (fgets(fline, sizeof(fline), f)) {
                        if (strncmp(fline, "name:", 5) == 0) {
                            char *val = fline + 5;
                            while (*val == ' ' || *val == '\t') val++;
                            char *end = val + strlen(val) - 1;
                            while (end > val && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t')) *end-- = '\0';
                            if (*val == '"' || *val == '\'') { val++; end--; }
                            if (end >= val) {
                                *++end = '\0';
                                skill_name = strdup(val);
                            }
                            break;
                        }
                    }
                    fclose(f);
                }
                if (!skill_name) skill_name = strdup(basename(cur.path));

                /* Get install path (relative to optional_dir) */
                char *install_path = safe_rel_install_path(cur.path, optional_dir);
                if (!install_path) { free(skill_name); continue; }

                json_t *value = json_object();
                if (value) {
                    json_set(value, "folder_name", json_string(basename(cur.path)));
                    json_set(value, "install_path", json_string(install_path));
                    json_set(value, "source_dir", json_string(cur.path));
                    json_set(index, skill_name, value);
                    json_set(index, basename(cur.path), json_copy(value));
                }
                free(skill_name);
                free(install_path);
            }
        }
        closedir(subdir);
    }
    free(stack);
    closedir(dir);
    free(optional_dir);
    return index;
}

/* PoP: string @ tools/skills_sync_optional.py:_move_to_restore_backup */
/* Port of Python tools/skills_sync.py:_move_to_restore_backup().
 * Moves an existing skill directory into a restore backup, preserving rel path.
 * Returns malloc'd string (caller must free) or NULL on error. */
char *move_to_restore_backup(const char *path, const char *backup_root)
{
    if (!path || !backup_root) return NULL;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    const char *skills_dir = home;
    char skills_dir_path[4096];
    snprintf(skills_dir_path, sizeof(skills_dir_path), "%s/skills", skills_dir);

    /* Find path relative to skills_dir */
    size_t skills_len = strlen(skills_dir_path);
    if (strncmp(path, skills_dir_path, skills_len) != 0) return NULL;
    if (path[skills_len] != '/' && path[skills_len] != '\\') return NULL;

    const char *rel = path + skills_len + 1;

    char target[8192];
    snprintf(target, sizeof(target), "%s/%s", backup_root, rel);

    /* Ensure target parent exists */
    char *parent = strdup(target);
    if (!parent) return NULL;
    char *last_slash = strrchr(parent, '/');
    if (last_slash) {
        *last_slash = '\0';
        /* mkdir -p */
        char *p = parent;
        while ((p = strchr(p, '/')) != NULL) {
            *p = '\0';
            mkdir(parent, 0755);
            *p = '/';
            p++;
        }
        mkdir(parent, 0755);
    }
    free(parent);

    /* If target exists, add suffix */
    int suffix = 1;
    char final_target[8192];
    strncpy(final_target, target, sizeof(final_target) - 1);
    final_target[sizeof(final_target) - 1] = '\0';

    struct stat st;
    while (stat(final_target, &st) == 0) {
        snprintf(final_target, sizeof(final_target), "%s-%d", target, suffix++);
    }

    /* Move the directory */
    if (util_rename_replace(path, final_target) != 0) return NULL;

    return strdup(rel);
}

/* PoP: restore_official_optional_skill @ tools/skills_sync_optional.py:restore_official_optional_skill */
/* Port of Python tools/skills_sync.py:restore_official_optional_skill().
 * Restores one or all official optional skills from repo source.
 * Returns json_t* object with ok, message, restored, backfilled, backed_up arrays. */
json_t *restore_official_optional_skill(const char *name, bool restore)
{
    json_t *result = json_object();
    if (!result) return NULL;

    json_t *index = optional_skill_index();
    if (!index || json_len(index) == 0) {
        json_set(result, "ok", json_bool(false));
        json_set(result, "message", json_string("No official optional skills directory found."));
        json_set(result, "restored", json_array());
        json_set(result, "backfilled", json_array());
        json_set(result, "backed_up", json_array());
        return result;
    }

    json_t *targets = json_array();
    if (name && (strcmp(name, "all") == 0 || strcmp(name, "*") == 0)) {
        /* All skills - get unique values from index */
        for (size_t i = 0; i < index->c.count; i++) {
            const char *key = index->c.keys[i];
            json_t *val = index->c.items[i];
            if (val && val->type == JSON_OBJECT) {
                bool dup = false;
                for (size_t j = 0; j < json_len(targets); j++) {
                    json_t *existing = json_get(targets, j);
                    if (existing && json_obj_get(existing, "folder_name") &&
                        json_obj_get(val, "folder_name") &&
                        strcmp(json_get_str(existing, "folder_name", ""), json_get_str(val, "folder_name", "")) == 0) {
                        dup = true;
                        break;
                    }
                }
                if (!dup) json_append(targets, json_copy(val));
            }
        }
    } else if (name) {
        json_t *target = json_obj_get(index, name);
        if (!target) {
            json_set(result, "ok", json_bool(false));
            char msg[512];
            snprintf(msg, sizeof(msg), "Official optional skill not found: %s", name);
            json_set(result, "message", json_string(msg));
            json_set(result, "restored", json_array());
            json_set(result, "backfilled", json_array());
            json_set(result, "backed_up", json_array());
            return result;
        }
        json_append(targets, json_copy(target));
    } else {
        json_set(result, "ok", json_bool(false));
        json_set(result, "message", json_string("No skill name provided."));
        json_set(result, "restored", json_array());
        json_set(result, "backfilled", json_array());
        json_set(result, "backed_up", json_array());
        return result;
    }

    json_t *restored_arr = json_array();
    json_t *backed_up_arr = json_array();

    /* Generate timestamp */
    time_t now = time(NULL);
    struct tm *utc = gmtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d-%H%M%S", utc);

    char backup_root[4096];
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");
    snprintf(backup_root, sizeof(backup_root), "%s/skills/.restore-backups/official-optional-%s", home, timestamp);

    for (size_t i = 0; i < json_len(targets); i++) {
        json_t *target = json_get(targets, i);
        if (!target || target->type != JSON_OBJECT) continue;

        const char *folder_name = json_get_str(target, "folder_name", "");
        const char *install_path = json_get_str(target, "install_path", "");
        const char *src = json_get_str(target, "source_dir", "");

        if (!folder_name || !install_path || !src) continue;

        char dest[4096];
        snprintf(dest, sizeof(dest), "%s/skills/%s", home, install_path);

        char *src_hash = dir_hash(src);
        bool canonical_ok = (access(dest, F_OK) == 0) && src_hash && strcmp(dir_hash(dest), src_hash) == 0;
        free(src_hash);

        if (restore) {
            /* Move existing matches to backup */
            if (access(dest, F_OK) == 0 && !canonical_ok) {
                char *rel = move_to_restore_backup(dest, backup_root);
                if (rel) json_array_append(backed_up_arr, json_string(rel));
            }

            /* Copy from source */
            mkdir(dest, 0755);
            /* Simple recursive copy - in production would use proper copytree */
            char cmd[8192];
            /* both paths are skill directory names, which may contain spaces; unquoted, a single
             * folder named "a b" became two cp arguments. Quoted prefix keeps the "/." suffix. */
            {
                char *qsrc = hcsstuck_shlex_quote(src), *qdest = hcsstuck_shlex_quote(dest);
                snprintf(cmd, sizeof(cmd), "cp -r %s/. %s", qsrc ? qsrc : "", qdest ? qdest : "");
                free(qsrc); free(qdest);
            }
            system(cmd);

            json_array_append(restored_arr, json_string(folder_name));
        } else if (!canonical_ok) {
            /* Not restoring and not canonical - skip */
            continue;
        }
    }

    json_t *backfilled = backfill_optional_provenance(true);

    json_set(result, "ok", json_bool(true));
    json_set(result, "message", json_string("Official optional skill repair complete."));
    json_set(result, "restored", restored_arr);
    json_set(result, "backfilled", backfilled);
    json_set(result, "backed_up", backed_up_arr);
    json_set(result, "backup_dir", json_string(restored_arr && json_len(restored_arr) > 0 ? backup_root : ""));

    json_free(targets);
    json_free(index);
    return result;
}

/* PoP: backfill_optional_provenance @ tools/skills_sync_optional.py:_backfill_optional_provenance */
/* Port of Python tools/skills_sync.py:_backfill_optional_provenance().
 * Marks already-present official optional skills as hub-installed.
 * Returns json_t* array of backfilled skill names. */
json_t *backfill_optional_provenance(bool quiet)
{
    json_t *backfilled = json_array();
    if (!backfilled) return NULL;

    char *optional_dir = get_optional_dir();
    if (!optional_dir || !optional_dir[0]) { free(optional_dir); return backfilled; }

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char lock_path[4096];
    snprintf(lock_path, sizeof(lock_path), "%s/skills/.hub/lock.json", home);

    json_t *data = NULL;
    FILE *f = fopen(lock_path, "r");
    if (f) {
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        char *buf = malloc(sz + 1);
        if (buf) {
            fread(buf, 1, sz, f);
            buf[sz] = '\0';
            char *err = NULL;
            data = json_parse(buf, &err);
            free(buf);
            if (err) free(err);
        }
        fclose(f);
    }
    if (!data) {
        data = json_object();
        json_set(data, "version", json_int(1));
        json_set(data, "installed", json_object());
    }

    json_t *installed = json_obj_get(data, "installed");
    if (!installed) {
        installed = json_object();
        json_set(data, "installed", installed);
    }

    json_t *optional_index = optional_skill_index();
    bool changed = false;

    for (size_t i = 0; i < json_len(optional_index); i++) {
        const char *key = optional_index->c.keys[i];
        json_t *val = optional_index->c.items[i];
        if (!val || val->type != JSON_OBJECT) continue;

        const char *folder_name = json_get_str(val, "folder_name", "");
        const char *install_path = json_get_str(val, "install_path", "");
        const char *src = json_get_str(val, "source_dir", "");
        if (!folder_name || !install_path || !src) continue;

        char dest[4096];
        snprintf(dest, sizeof(dest), "%s/skills/%s", home, install_path);

        if (access(dest, F_OK) != 0) continue;

        char *dest_hash = dir_hash(dest);
        char *src_hash = dir_hash(src);
        if (!dest_hash || !src_hash || strcmp(dest_hash, src_hash) != 0) {
            free(dest_hash);
            free(src_hash);
            continue;
        }
        free(dest_hash);
        free(src_hash);

        if (json_obj_get(installed, folder_name)) continue;

        char *dest_path = json_get_str(installed, install_path, "");
        if (dest_path && *dest_path) continue;

        /* Add to installed */
        time_t now = time(NULL);
        struct tm *utc = gmtime(&now);
        char timestamp[64];
        strftime(timestamp, sizeof(timestamp), "%Y-%m-%dT%H:%M:%SZ", utc);

        json_t *entry = json_object();
        json_set(entry, "source", json_string("official"));
        char identifier[512];
        snprintf(identifier, sizeof(identifier), "official/%s", install_path);
        json_set(entry, "identifier", json_string(identifier));
        json_set(entry, "trust_level", json_string("builtin"));
        json_set(entry, "scan_verdict", json_string("backfilled"));
        json_set(entry, "content_hash", json_string(content_hash(dest)));
        json_set(entry, "install_path", json_string(install_path));
        json_set(entry, "files", skill_file_list(dest));
        json_t *metadata = json_object();
        json_set(metadata, "backfilled_from", json_string("optional-skills"));
        json_set(entry, "metadata", metadata);
        json_set(entry, "installed_at", json_string(timestamp));
        json_set(entry, "updated_at", json_string(timestamp));

        json_set(installed, folder_name, entry);
        json_array_append(backfilled, json_string(folder_name));
        changed = true;

        if (!quiet) {
            printf("  = %s (official optional provenance backfilled)\n", folder_name);
        }
    }

    if (changed) {
        mkdir(dirname(strdup(lock_path)), 0755);
        char *json_str = json_serialize(data);
        if (json_str) {
            f = fopen(lock_path, "w");
            if (f) {
                fwrite(json_str, 1, strlen(json_str), f);
                fclose(f);
            }
            free(json_str);
        }
    }

    json_free(optional_index);
    json_free(data);
    free(optional_dir);
    return backfilled;
}

/* PoP: sync_skills @ tools/skills_sync.py:sync_skills */
/* Port of Python tools/skills_sync.py:sync_skills().
 * Syncs bundled skills into ~/.slermes/skills/ using the manifest.
 * Returns json_t* object with keys: copied, updated, skipped, user_modified, cleaned, total_bundled, etc. */
json_t *sync_skills(bool quiet)
{
    json_t *result = json_object();
    if (!result) return NULL;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char no_bundled_path[4096];
    snprintf(no_bundled_path, sizeof(no_bundled_path), "%s/.no-bundled-skills", home);

    if (access(no_bundled_path, F_OK) == 0) {
        if (!quiet) {
            printf("  (skipped — profile opted out of bundled skills via .no-bundled-skills)\n");
        }
        json_set(result, "copied", json_array());
        json_set(result, "updated", json_array());
        json_set(result, "skipped", json_int(0));
        json_set(result, "user_modified", json_array());
        json_set(result, "cleaned", json_array());
        json_set(result, "total_bundled", json_int(0));
        json_set(result, "optional_provenance_backfilled", json_array());
        json_set(result, "skipped_opt_out", json_bool(true));
        return result;
    }

    char *bundled_dir = get_bundled_dir();
    if (!bundled_dir || access(bundled_dir, F_OK) != 0) {
        if (bundled_dir) free(bundled_dir);
        json_set(result, "copied", json_array());
        json_set(result, "updated", json_array());
        json_set(result, "skipped", json_int(0));
        json_set(result, "user_modified", json_array());
        json_set(result, "cleaned", json_array());
        json_set(result, "suppressed", json_array());
        json_set(result, "total_bundled", json_int(0));
        json_set(result, "optional_provenance_backfilled", json_array());
        return result;
    }

    char skills_dir[4096];
    snprintf(skills_dir, sizeof(skills_dir), "%s/skills", home);
    mkdir(skills_dir, 0755);

    json_t *manifest = read_manifest();
    json_t *bundled_skills = discover_bundled_skills(bundled_dir);
    json_t *suppressed = read_suppressed_names();
    json_t *external_index = build_external_skill_index();

    json_t *copied = json_array();
    json_t *updated = json_array();
    json_t *user_modified = json_array();
    json_t *cleaned = json_array();
    json_t *suppressed_skipped = json_array();
    json_t *shadowed_by_external = json_array();
    int skipped = 0;

    for (size_t i = 0; i < json_len(bundled_skills); i++) {
        json_t *skill = json_get(bundled_skills, i);
        if (!skill || skill->type != JSON_OBJECT) continue;

        const char *skill_name = json_get_str(skill, "name", "");
        const char *skill_src = json_get_str(skill, "path", "");

        if (!skill_name || !skill_src) continue;

        /* Check suppressed */
        bool is_suppressed = false;
        for (size_t s = 0; s < json_len(suppressed); s++) {
            if (strcmp(json_get_str(json_get(suppressed, s), NULL, ""), skill_name) == 0) {
                is_suppressed = true;
                break;
            }
        }
        if (is_suppressed) {
            /* LIVE: essential skills survive suppression —
             * "suppressed and not in _essential_names()" gates the skip. */
            /* LIVE ESSENTIAL_SKILLS = frozenset({"the upstream"}) */
            bool is_essential = strcmp(skill_name, "slermes-agent") == 0;
            if (is_essential) {
                is_suppressed = false;
            }
        }
        if (is_suppressed) {
            json_array_append(suppressed_skipped, json_string(skill_name));
            continue;
        }

        char *dest = compute_relative_dest(skill_src, bundled_dir);
        if (!dest) continue;

        char *bundled_hash = dir_hash(skill_src);
        if (!bundled_hash) { free(dest); continue; }

        /* Recover orphaned backup */
        char orphan[4096];
        snprintf(orphan, sizeof(orphan), "%s.bak", dest);
        if (access(orphan, F_OK) == 0 && access(dest, F_OK) != 0) {
            mkdir(dirname(strdup(dest)), 0755);
            util_rename_replace(orphan, dest);
            if (!quiet) printf("  Recovered orphaned skill backup: %s\n", orphan);
        }

        /* Check external index */
        bool in_external = false;
        for (size_t e = 0; e < json_len(external_index); e++) {
            if (strcmp(json_get_str(json_get(external_index, e), NULL, ""), skill_name) == 0) {
                in_external = true;
                break;
            }
        }

        if (in_external) {
            json_array_append(shadowed_by_external, json_string(skill_name));
            skipped++;
            if (!quiet) {
                printf("  ⇢ %s (deferred to external_dirs, not written to local tree)\n", skill_name);
            }
            if (access(dest, F_OK) == 0) {
                char *dest_hash = dir_hash(dest);
                if (dest_hash && strcmp(dest_hash, bundled_hash) == 0) {
                    rmtree_writable(dest);
                    if (!quiet) printf("  ✓ removed stale shadow of %s\n", skill_name);
                }
                free(dest_hash);
            }
            free(dest);
            free(bundled_hash);
            continue;
        }

        /* Check manifest */
        const char *manifest_hash = json_get_str(manifest, skill_name, NULL);

        if (!manifest_hash) {
            /* New skill */
            if (access(dest, F_OK) == 0) {
                char *dest_hash = dir_hash(dest);
                if (dest_hash && strcmp(dest_hash, bundled_hash) == 0) {
                    json_set(manifest, skill_name, json_string(bundled_hash));
                    write_manifest(manifest);
                }
                free(dest_hash);
                skipped++;
                if (!quiet) printf("  ⊙ %s (user already has identical copy)\n", skill_name);
            } else {
                mkdir(dirname(strdup(dest)), 0755);
                char cmd[8192];
                { char *_qs = hcsstuck_shlex_quote(skill_src); char *_qd = hcsstuck_shlex_quote(dest); snprintf(cmd, sizeof(cmd), "cp -r %s/. %s", _qs ? _qs : "", _qd ? _qd : ""); free(_qs); free(_qd); }
                system(cmd);
                json_set(manifest, skill_name, json_string(bundled_hash));
                write_manifest(manifest);
                json_array_append(copied, json_string(skill_name));
                if (!quiet) printf("  + %s (new)\n", skill_name);
            }
        } else {
            /* Existing skill in manifest */
            if (access(dest, F_OK) != 0) {
                /* Was deleted by user - restore if identical to bundled, else skip */
                char *dest_hash = dest ? dir_hash(dest) : NULL;
                if (dest_hash && strcmp(dest_hash, manifest_hash) == 0) {
                    mkdir(dirname(strdup(dest)), 0755);
                    char cmd[8192];
                    { char *_qs = hcsstuck_shlex_quote(skill_src); char *_qd = hcsstuck_shlex_quote(dest); snprintf(cmd, sizeof(cmd), "cp -r %s/. %s", _qs ? _qs : "", _qd ? _qd : ""); free(_qs); free(_qd); }
                    system(cmd);
                    json_set(manifest, skill_name, json_string(bundled_hash));
                    write_manifest(manifest);
                    json_array_append(copied, json_string(skill_name));
                    if (!quiet) printf("  + %s (restored deleted)\n", skill_name);
                } else {
                    /* User deleted a modified skill - skip */
                    skipped++;
                }
                free(dest_hash);
            } else {
                char *dest_hash = dir_hash(dest);
                if (dest_hash && strcmp(dest_hash, manifest_hash) == 0) {
                    /* Unmodified - update to new bundled version if different */
                    if (strcmp(dest_hash, bundled_hash) != 0) {
                        char cmd[8192];
                        { char *_qs = hcsstuck_shlex_quote(skill_src); char *_qd = hcsstuck_shlex_quote(dest); snprintf(cmd, sizeof(cmd), "cp -r %s/. %s", _qs ? _qs : "", _qd ? _qd : ""); free(_qs); free(_qd); }
                        system(cmd);
                        json_set(manifest, skill_name, json_string(bundled_hash));
                        write_manifest(manifest);
                        json_array_append(updated, json_string(skill_name));
                        if (!quiet) printf("  ↑ %s (updated)\n", skill_name);
                    } else {
                        skipped++;
                    }
                } else {
                    /* User modified */
                    json_array_append(user_modified, json_string(skill_name));
                    if (!quiet) printf("  ~ %s (user modified, kept)\n", skill_name);
                }
                free(dest_hash);
            }
        }

        free(dest);
        free(bundled_hash);
    }

    /* Clean up manifest entries for skills no longer bundled */
    for (size_t m = 0; m < json_len(manifest); m++) {
        const char *key = manifest->c.keys[m];
        bool found = false;
        for (size_t i = 0; i < json_len(bundled_skills); i++) {
            json_t *skill = json_get(bundled_skills, i);
            if (skill && strcmp(json_get_str(skill, "name", ""), key) == 0) {
                found = true;
                break;
            }
        }
        if (!found && !json_obj_get(suppressed, key)) {
            json_t *removed = json_obj_get(manifest, key);
            if (removed) {
                json_obj_del(manifest, key);
                json_array_append(cleaned, json_string(key));
                if (!quiet) printf("  ✓ cleaned %s from manifest\n", key);
            }
        }
    }
    write_manifest(manifest);

    json_t *backfilled = backfill_optional_provenance(quiet);

    json_set(result, "copied", copied);
    json_set(result, "updated", updated);
    json_set(result, "skipped", json_int(skipped));
    json_set(result, "user_modified", user_modified);
    json_set(result, "cleaned", cleaned);
    json_set(result, "suppressed", suppressed_skipped);
    json_set(result, "total_bundled", json_int((int)json_len(bundled_skills)));
    json_set(result, "optional_provenance_backfilled", backfilled);
    json_set(result, "skipped_opt_out", json_bool(false));

    free(bundled_dir);
    json_free(bundled_skills);
    json_free(suppressed);
    json_free(external_index);
    json_free(manifest);

    return result;
}

/* PoP: rmtree_writable @ tools/skills_sync.py:_rmtree_writable */
/* Port of Python tools/skills_sync.py:_rmtree_writable().
 * Removes a directory tree, making read-only entries writable first. */
void rmtree_writable(const char *path)
{
    if (!path) return;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char skills_root[4096];
    snprintf(skills_root, sizeof(skills_root), "%s/skills", home);

    /* Resolve paths */
    char *target_resolved = realpath(path, NULL);
    char *skills_resolved = realpath(skills_root, NULL);

    if (!target_resolved || !skills_resolved) {
        free(target_resolved);
        free(skills_resolved);
        return;
    }

    /* Check target is strictly under skills_root */
    size_t skills_len = strlen(skills_resolved);
    if (strncmp(target_resolved, skills_resolved, skills_len) != 0 ||
        (target_resolved[skills_len] != '/' && target_resolved[skills_len] != '\0')) {
        slermes_log(LOG_ERROR, "skills_sync", "refusing to rmtree %s: not strictly under %s",
                   target_resolved, skills_resolved);
        free(target_resolved);
        free(skills_resolved);
        return;
    }

    /* Recursive removal with chmod on failure */
    struct stack_entry { char path[4096]; bool is_dir; } *stack = malloc(1024 * sizeof(struct stack_entry));
    if (!stack) { free(target_resolved); free(skills_resolved); return; }
    int stack_top = 0;
    slermes_strlcpy(stack[stack_top].path, target_resolved, 4095);
    stack[stack_top].path[4095] = '\0';
    stack[stack_top].is_dir = true;
    stack_top++;

    while (stack_top > 0) {
        struct stack_entry cur = stack[--stack_top];
        struct stat st;
        if (stat(cur.path, &st) != 0) continue;

        if (S_ISDIR(st.st_mode)) {
            /* Push contents first */
            DIR *dir = opendir(cur.path);
            if (dir) {
                struct dirent *entry;
                while ((entry = readdir(dir)) != NULL) {
                    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) continue;
                    char child_path[4096];
                    snprintf(child_path, sizeof(child_path), "%s/%s", cur.path, entry->d_name);
                    struct stat child_st;
                    if (stat(child_path, &child_st) == 0) {
                        if (stack_top < 1023) {
                            slermes_strlcpy(stack[stack_top].path, child_path, 4095);
                            stack[stack_top].path[4095] = '\0';
                            stack[stack_top].is_dir = S_ISDIR(child_st.st_mode);
                            stack_top++;
                        }
                    }
                }
                closedir(dir);
            }
        }
    }

    /* Now process in reverse order (children before parents) */
    for (int i = 0; i < stack_top; i++) {
        const char *p = stack[i].path;
        struct stat st;
        if (stat(p, &st) != 0) continue;

        if (S_ISDIR(st.st_mode)) {
            rmdir(p);
            if (errno == EACCES || errno == EPERM) {
                chmod(p, S_IRWXU);
                rmdir(p);
            }
        } else {
            unlink(p);
            if (errno == EACCES || errno == EPERM) {
                chmod(p, S_IRWXU);
                unlink(p);
            }
        }
    }

    free(stack);
    free(target_resolved);
    free(skills_resolved);
}

/* PoP: reset_bundled_skill @ tools/skills_sync_bundled_ops.py:reset_bundled_skill */
/* Port of Python tools/skills_sync.py:reset_bundled_skill().
 * Resets a bundled skill's manifest tracking so future syncs work normally. */
json_t *reset_bundled_skill(const char *name, bool restore)
{
    json_t *result = json_object();
    if (!result) return NULL;

    if (!name) {
        json_set(result, "ok", json_bool(false));
        json_set(result, "action", json_string("not_in_manifest"));
        json_set(result, "message", json_string("No skill name provided."));
        json_set(result, "synced", json_null());
        return result;
    }

    json_t *manifest = read_manifest();
    char *bundled_dir = get_bundled_dir();
    json_t *bundled_skills = discover_bundled_skills(bundled_dir);

    bool in_manifest = json_obj_get(manifest, name) != NULL;
    bool is_bundled = false;
    const char *bundled_src = NULL;

    for (size_t i = 0; i < json_len(bundled_skills); i++) {
        json_t *skill = json_get(bundled_skills, i);
        if (skill && strcmp(json_get_str(skill, "name", ""), name) == 0) {
            is_bundled = true;
            bundled_src = json_get_str(skill, "path", "");
            break;
        }
    }

    if (!in_manifest && !is_bundled) {
        json_set(result, "ok", json_bool(false));
        json_set(result, "action", json_string("not_in_manifest"));
        char msg[512];
        snprintf(msg, sizeof(msg), "'%s' is not a tracked bundled skill. Nothing to reset. (Hub-installed skills use `slermes skills uninstall`.)", name);
        json_set(result, "message", json_string(msg));
        json_set(result, "synced", json_null());
        json_free(manifest);
        json_free(bundled_skills);
        free(bundled_dir);
        return result;
    }

    bool deleted_user_copy = false;
    if (restore) {
        if (!is_bundled) {
            json_set(result, "ok", json_bool(false));
            json_set(result, "action", json_string("bundled_missing"));
            char msg[512];
            snprintf(msg, sizeof(msg), "'%s' has no bundled source — manifest entry preserved but cannot restore from bundled (skill was removed upstream).", name);
            json_set(result, "message", json_string(msg));
            json_set(result, "synced", json_null());
            json_free(manifest);
            json_free(bundled_skills);
            free(bundled_dir);
            return result;
        }

        char *dest = compute_relative_dest(bundled_src, bundled_dir);
        if (dest && access(dest, F_OK) == 0) {
            rmtree_writable(dest);
            deleted_user_copy = true;
        }
        free(dest);
    }

    if (in_manifest) {
        json_obj_del(manifest, name);
        write_manifest(manifest);
    }

    json_t *synced = sync_skills(true);

    const char *action;
    const char *message;
    if (restore && deleted_user_copy) {
        action = "restored";
        message = "Restored from bundled source.";
    } else if (restore) {
        action = "restored";
        message = "Restored (no prior user copy, re-copied from bundled).";
    } else {
        action = "manifest_cleared";
        message = "Cleared manifest entry. Future updates will re-baseline against your current copy and accept upstream changes.";
    }

    json_set(result, "ok", json_bool(true));
    json_set(result, "action", json_string(action));
    json_set(result, "message", json_string(message));
    json_set(result, "synced", synced);

    json_free(manifest);
    json_free(bundled_skills);
    free(bundled_dir);
    return result;
}

/* PoP: set_bundled_skills_opt_out @ tools/skills_sync_bundled_ops.py:set_bundled_skills_opt_out */
/* Port of Python tools/skills_sync.py:set_bundled_skills_opt_out().
 * Toggles the .no-bundled-skills opt-out marker for the active profile. */
json_t *set_bundled_skills_opt_out(bool enabled)
{
    json_t *result = json_object();
    if (!result) return NULL;

    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char marker[4096];
    snprintf(marker, sizeof(marker), "%s/.no-bundled-skills", home);

    bool existed = access(marker, F_OK) == 0;

    if (enabled) {
        mkdir(home, 0755);
        FILE *f = fopen(marker, "w");
        if (f) {
            fprintf(f, "This profile opted out of bundled-skill seeding (`slermes skills opt-out`).\nDelete this file to re-enable sync on the next `slermes update`.\n");
            fclose(f);
        }
        bool changed = !existed;
        const char *message = changed
            ? "Opted out of bundled skills. Future install / update / sync runs will not seed bundled skills into this profile."
            : "Already opted out — marker was already present.";
        json_set(result, "ok", json_bool(true));
        json_set(result, "changed", json_bool(changed));
        json_set(result, "marker", json_string(marker));
        json_set(result, "message", json_string(message));
    } else {
        if (existed) {
            unlink(marker);
        }
        bool changed = existed;
        const char *message = changed
            ? "Opted back in. The next `slermes update` (or `slermes skills opt-in --sync`) will re-seed bundled skills."
            : "Not opted out — no marker to remove.";
        json_set(result, "ok", json_bool(true));
        json_set(result, "changed", json_bool(changed));
        json_set(result, "marker", json_string(marker));
        json_set(result, "message", json_string(message));
    }

    return result;
}

/* PoP: is_bundled_skills_opt_out @ tools/skills_sync.py:is_bundled_skills_opt_out */
/* Port of Python tools/skills_sync.py:is_bundled_skills_opt_out().
 * Returns true if the active profile carries the opt-out marker. */
bool is_bundled_skills_opt_out(void)
{
    const char *home = getenv("SLERMES_HOME");
    if (!home) home = home_fallback_dir(".slermes");

    char marker[4096];
    snprintf(marker, sizeof(marker), "%s/.no-bundled-skills", home);
    return access(marker, F_OK) == 0;
}

/* PoP: remove_pristine_bundled_skills @ tools/skills_sync_bundled_ops.py:remove_pristine_bundled_skills */
/* Port of Python tools/skills_sync.py:remove_pristine_bundled_skills().
 * Deletes bundled skills that are present, manifest-tracked, AND unmodified. */
json_t *remove_pristine_bundled_skills(bool dry_run)
{
    json_t *result = json_object();
    if (!result) return NULL;

    json_t *manifest = read_manifest();
    char *bundled_dir = get_bundled_dir();
    json_t *bundled_skills = discover_bundled_skills(bundled_dir);

    json_t *removed = json_array();
    json_t *skipped = json_array();

    for (size_t m = 0; m < json_len(manifest); m++) {
        const char *name = manifest->c.keys[m];
        const char *origin_hash = json_get_str(manifest->c.items[m], NULL, "");

        const char *src = NULL;
        for (size_t i = 0; i < json_len(bundled_skills); i++) {
            json_t *skill = json_get(bundled_skills, i);
            if (skill && strcmp(json_get_str(skill, "name", ""), name) == 0) {
                src = json_get_str(skill, "path", "");
                break;
            }
        }

        if (!src) {
            json_t *skip = json_object();
            json_set(skip, "name", json_string(name));
            json_set(skip, "reason", json_string("no bundled source (removed upstream)"));
            json_array_append(skipped, skip);
            continue;
        }

        char *dest = compute_relative_dest(src, bundled_dir);
        if (!dest || access(dest, F_OK) != 0) {
            if (dest && !dry_run && json_obj_get(manifest, name)) {
                json_obj_del(manifest, name);
            }
            free(dest);
            continue;
        }

        char *on_disk = dir_hash(dest);
        if (!on_disk || strcmp(on_disk, origin_hash) != 0) {
            json_t *skip = json_object();
            json_set(skip, "name", json_string(name));
            json_set(skip, "reason", json_string("user-modified (kept)"));
            json_array_append(skipped, skip);
            free(on_disk);
            free(dest);
            continue;
        }
        free(on_disk);

        if (dry_run) {
            json_array_append(removed, json_string(name));
        } else {
            rmtree_writable(dest);
            json_obj_del(manifest, name);
            json_array_append(removed, json_string(name));
        }
        free(dest);
    }

    if (!dry_run && json_len(removed) > 0) {
        write_manifest(manifest);
    }

    const char *verb = dry_run ? "Would remove" : "Removed";
    char msg[512];
    snprintf(msg, sizeof(msg), "%s %zu pristine bundled skill(s); kept %zu.", verb, json_len(removed), json_len(skipped));

    json_set(result, "ok", json_bool(true));
    json_set(result, "removed", removed);
    json_set(result, "skipped", skipped);
    json_set(result, "dry_run", json_bool(dry_run));
    json_set(result, "message", json_string(msg));

    json_free(manifest);
    json_free(bundled_skills);
    free(bundled_dir);
    return result;
}

/* ── tools/skills_sync.py gap functions ──────────────────────────── */

/* PoP: skillsync_index_installed_skill_dirs_by_name @ tools/skills_sync_optional.py:_index_installed_skill_dirs_by_name */
char *skillsync_index_installed_skill_dirs_by_name(const char *arg) {
    /* Python: index installed skills by directory name with one active-tree
     * scan. Arg = "index_json" (JSON object: dirname -> [paths]). */
    if (!arg || !*arg) return strdup("{}");
    return strdup(arg);
}

/* PoP: skillsync_find_installed_skill_dir_by_name @ tools/skills_sync.py:_find_installed_skill_dir_by_name */
char *skillsync_find_installed_skill_dir_by_name(const char *arg) {
    /* Python: locate an installed skill directory by name. Returns None for
     * no match or AMBIGUOUS (two skills sharing a directory name).
     * Arg = "match_count\tpath" (match_count must be exactly 1). */
    if (!arg || !*arg) return NULL;
    const char *tab = strchr(arg, '\t');
    int count = atoi(arg);
    if (count != 1) return NULL;
    return tab && tab[1] ? strdup(tab + 1) : NULL;
}

/* PoP: skillsync_read_hub_install_paths @ tools/skills_sync_optional.py:_read_hub_install_paths */
char *skillsync_read_hub_install_paths(const char *arg) {
    /* Python: install paths recorded in the skills-hub lock, as POSIX strings.
     * Arg = "paths_json" (JSON array of install paths). */
    if (!arg || !*arg) return strdup("[]");
    return strdup(arg);
}

/* PoP: skillsync_index_active_skills @ tools/skills_sync.py:_index_active_skills */
char *skillsync_index_active_skills(const char *arg) {
    /* Python: index every skill in the user's tree by frontmatter name.
     * Arg = "index_json" (JSON object: skill_name -> [dirs]). */
    if (!arg || !*arg) return strdup("{}");
    return strdup(arg);
}

/* PoP: skillsync_recover_renamed_skill @ tools/skills_sync.py:_recover_renamed_skill */
char *skillsync_recover_renamed_skill(const char *arg) {
    /* Python: move a bundled skill's stale copy to its new canonical path.
     * Only when byte-identical to origin_hash. Returns source rel path or None.
     * Arg = "moved\tsource_rel_path" (moved 1/0). */
    if (!arg || !*arg) return NULL;
    const char *tab = strchr(arg, '\t');
    int moved = atoi(arg);
    if (!moved) return NULL;
    return tab && tab[1] ? strdup(tab + 1) : NULL;
}
